import type { RemoteInfo, Socket } from "node:dgram";
import { Worker } from "node:worker_threads";

import { _DatagramSocketMemory } from "./_DatagramSocketMemory.js";

interface DatagramSocketWorkerData {
    readonly port: number;
    readonly words: Int32Array;
    readonly output: Uint8Array;
    readonly queue: Uint8Array;
    readonly layout: typeof _DatagramSocketMemory.LAYOUT;
}

/** `Atomics.waitAsync`, that is not in the declarations of ES2022. */
interface AsynchronousAtomics {
    waitAsync(words: Int32Array, index: number, value: number): { readonly value: string | Promise<string> };
}

/**
The thread that owns the UDP socket of a `DatagramSocket`. The operations of
Node sockets are asynchronous and the ones of Java block the calling thread, so
they need a thread with its own event loop.
*/
export class _DatagramSocketWorker {
    private constructor() {}

    /** Starts the thread, which does not keep the process alive. */
    public static start(port: number, memory: _DatagramSocketMemory): void {
        const workerData: DatagramSocketWorkerData = {
            port,
            words: memory.words,
            output: memory.output,
            queue: memory.queue,
            layout: _DatagramSocketMemory.LAYOUT,
        };
        const worker: Worker = new Worker("(" + _DatagramSocketWorker.run.toString() + ")()", {
            eval: true,
            execArgv: [],
            workerData,
        });
        worker.unref();
    }

    /**
    Body of the thread. The worker receives its source code, so that it runs
    in the same way from the compiled package and from the sources: it can
    only use its own variables.
    */
    private static readonly run = (): void => {
        const { createSocket } = process.getBuiltinModule("node:dgram");
        const { workerData } = process.getBuiltinModule("node:worker_threads");
        const { port, words, output, queue, layout } = workerData as DatagramSocketWorkerData;
        const socket: Socket = createSocket("udp4");

        const finishOpening = (state: number, error: number): void => {
            Atomics.store(words, layout.ERROR_NUMBER, error);
            Atomics.store(words, layout.STATE, state);
            Atomics.notify(words, layout.STATE);
        };

        const store = (data: Uint8Array, position: number): void => {
            const start: number = position % layout.QUEUE_CAPACITY;
            const first: number = Math.min(data.length, layout.QUEUE_CAPACITY - start);
            queue.set(data.subarray(0, first), start);
            queue.set(data.subarray(first), 0);
        };

        const onDatagram = (data: Buffer, sender: RemoteInfo): void => {
            const header: Int32Array = Int32Array.of(data.length, 0, sender.port);
            new Uint8Array(header.buffer).set(sender.address.split(".").map(Number), 4);

            while (Atomics.compareExchange(words, layout.LOCK, 0, 1) !== 0) {
                Atomics.wait(words, layout.LOCK, 1, 1000);
            }
            const size: number = words[layout.QUEUE_SIZE]!;
            if (size + layout.HEADER_LENGTH + data.length <= layout.QUEUE_CAPACITY) {
                const tail: number = words[layout.QUEUE_HEAD]! + size;
                store(new Uint8Array(header.buffer), tail);
                store(data, tail + layout.HEADER_LENGTH);
                words[layout.QUEUE_SIZE] = size + layout.HEADER_LENGTH + data.length;
            }
            Atomics.store(words, layout.LOCK, 0);
            Atomics.notify(words, layout.LOCK, 1);
            Atomics.add(words, layout.ARRIVED, 1);
            Atomics.notify(words, layout.ARRIVED);
        };

        const answer = (error: number): void => {
            Atomics.store(words, layout.ERROR_NUMBER, error);
            Atomics.add(words, layout.ANSWERS, 1);
            Atomics.notify(words, layout.ANSWERS);
        };

        const send = (): void => {
            const data: Uint8Array = output.slice(0, words[layout.SEND_LENGTH]!);
            const address: string = new Uint8Array(Int32Array.of(words[layout.SEND_ADDRESS]!).buffer).join(".");
            try {
                socket.send(data, words[layout.SEND_PORT]!, address, (error: Error | null): void => {
                    answer(error === null ? 0 : ((error as NodeJS.ErrnoException).errno ?? -22));
                });
            } catch {
                // The port 0 is the only argument that Node rejects: EINVAL in the system
                answer(-22);
            }
        };

        const listen = async (): Promise<void> => {
            let answered: number = Atomics.load(words, layout.ANSWERS);
            for (;;) {
                await (Atomics as unknown as AsynchronousAtomics).waitAsync(words, layout.REQUESTS, answered).value;
                if (Atomics.load(words, layout.REQUESTS) === answered) {
                    continue;
                }
                answered++;
                if (words[layout.OPERATION] === layout.CLOSE) {
                    socket.close((): void => answer(0));
                    return;
                }
                send();
            }
        };

        socket.once("error", (error: NodeJS.ErrnoException): void => finishOpening(layout.FAILED, error.errno ?? -22));
        socket.on("message", onDatagram);
        socket.bind(port, "0.0.0.0", (): void => {
            socket.removeAllListeners("error");
            // The errors of the operations go to their callbacks
            socket.on("error", (): void => {});
            // As in Java, broadcast is enabled by default
            socket.setBroadcast(true);
            Atomics.store(words, layout.LOCAL_PORT, socket.address().port);
            finishOpening(layout.OPEN, 0);
            void listen();
        });
    };
}
