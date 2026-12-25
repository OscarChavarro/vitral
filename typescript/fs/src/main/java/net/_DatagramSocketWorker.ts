import type { RemoteInfo, Socket } from "node:dgram";
import { Worker } from "node:worker_threads";

import { _DatagramSocketMemory } from "./_DatagramSocketMemory.js";

interface DatagramSocketWorkerData {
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
The thread that owns the UDP socket of a `DatagramSocket` or a
`DatagramChannel`. The operations of
Node sockets are asynchronous and the ones of Java block the calling thread, so
they need a thread with its own event loop.
*/
export class _DatagramSocketWorker {
    private constructor() {}

    /** Starts the thread, which does not keep the process alive. */
    public static start(memory: _DatagramSocketMemory): void {
        const workerData: DatagramSocketWorkerData = {
            words: memory.getWords(),
            output: memory.getOutput(),
            queue: memory.getQueue(),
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
        const { words, output, queue, layout } = workerData as DatagramSocketWorkerData;
        const socket: Socket = createSocket("udp4");
        // The socket does not keep the thread alive until it is bound
        const keepAlive: NodeJS.Timeout = setInterval((): void => {}, 0x7fffffff);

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

        const addressOf = (word: number): string => new Uint8Array(Int32Array.of(word).buffer).join(".");
        const numberOf = (error: unknown): number => (error as NodeJS.ErrnoException).errno ?? -22;

        const setBroadcast = (): void => {
            try {
                socket.setBroadcast(words[layout.BROADCAST] !== 0);
                answer(0);
            } catch (error) {
                answer(numberOf(error));
            }
        };

        const bind = (): void => {
            const onError = (error: Error): void => {
                socket.off("listening", onListening);
                answer(numberOf(error));
            };
            const onListening = (): void => {
                socket.off("error", onError);
                // The errors of the operations go to their callbacks
                socket.on("error", (): void => {});
                const local = socket.address();
                const address: Uint8Array = Uint8Array.from(local.address.split(".").map(Number));
                Atomics.store(words, layout.LOCAL_ADDRESS, new Int32Array(address.buffer)[0]!);
                Atomics.store(words, layout.LOCAL_PORT, local.port);
                setBroadcast();
            };
            socket.once("error", onError);
            socket.once("listening", onListening);
            socket.bind(words[layout.TARGET_PORT]!, addressOf(words[layout.TARGET_ADDRESS]!));
        };

        const send = (): void => {
            const data: Uint8Array = output.slice(0, words[layout.SEND_LENGTH]!);
            try {
                socket.send(
                    data,
                    words[layout.TARGET_PORT]!,
                    addressOf(words[layout.TARGET_ADDRESS]!),
                    (error: Error | null): void => answer(error === null ? 0 : numberOf(error)),
                );
            } catch {
                // The port 0 is the only argument that Node rejects: EINVAL in the system
                answer(-22);
            }
        };

        const listen = async (): Promise<void> => {
            let answered: number = 0;
            for (;;) {
                await (Atomics as unknown as AsynchronousAtomics).waitAsync(words, layout.REQUESTS, answered).value;
                if (Atomics.load(words, layout.REQUESTS) === answered) {
                    continue;
                }
                answered++;
                switch (words[layout.OPERATION]) {
                    case layout.BIND:
                        bind();
                        break;
                    case layout.SEND:
                        send();
                        break;
                    case layout.SET_BROADCAST:
                        setBroadcast();
                        break;
                    default:
                        clearInterval(keepAlive);
                        socket.close((): void => answer(0));
                        return;
                }
            }
        };

        socket.on("message", onDatagram);
        void listen();
    };
}
