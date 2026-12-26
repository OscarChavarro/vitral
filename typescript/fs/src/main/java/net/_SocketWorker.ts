import type { Server, Socket } from "node:net";
import { Worker } from "node:worker_threads";

import { _SocketMemory } from "./_SocketMemory.js";

interface SocketWorkerData {
    readonly buffer: SharedArrayBuffer;
    readonly server: boolean;
    readonly layout: typeof _SocketMemory.LAYOUT;
}

/** `Atomics.waitAsync`, that is not in the declarations of ES2022. */
interface AsynchronousAtomics {
    waitAsync(words: Int32Array, index: number, value: number): { readonly value: string | Promise<string> };
}

/** A socket of Node, and the negative number of its last error, or 0. */
interface Connection {
    readonly socket: Socket;
    error: number;
}

/**
The thread that owns the TCP socket of a `Socket`, or the one of a
`ServerSocket` and the connections that it accepted (Node does not move a
socket to another thread). The operations of Node sockets are asynchronous and
the ones of Java block the calling thread, so they need a thread with its own
event loop.
*/
export class _SocketWorker {
    private constructor() {}

    /**
    Starts the thread, which does not keep the process alive. A message with
    the buffer of a new `_SocketMemory` gives it to the first connection that
    waits in a server.
    */
    public static start(memory: _SocketMemory, server: boolean): Worker {
        const workerData: SocketWorkerData = {
            buffer: memory.getBuffer(),
            server,
            layout: _SocketMemory.LAYOUT,
        };
        const worker: Worker = new Worker("(" + _SocketWorker.run.toString() + ")()", {
            eval: true,
            execArgv: [],
            workerData,
        });
        worker.unref();
        return worker;
    }

    /**
    Body of the thread. The worker receives its source code, so that it runs
    in the same way from the compiled package and from the sources: it can
    only use its own variables.
    */
    private static readonly run = (): void => {
        const { connect, createServer } = process.getBuiltinModule("node:net");
        const { parentPort, workerData } = process.getBuiltinModule("node:worker_threads");
        const { buffer: firstBuffer, server: isServer, layout } = workerData as SocketWorkerData;
        const EPIPE = -32;

        // The thread lives while one of its sockets is open
        const keepAlive: NodeJS.Timeout = setInterval((): void => {}, 0x7fffffff);
        let openSockets = 1;

        const addressOf = (word: number): string => new Uint8Array(Int32Array.of(word).buffer).join(".");
        const numberOf = (error: unknown): number => (error as NodeJS.ErrnoException).errno ?? EPIPE;

        const wordsOf = (buffer: SharedArrayBuffer): Int32Array => new Int32Array(buffer, 0, layout.WORD_COUNT);

        const answer = (words: Int32Array, error: number): void => {
            Atomics.store(words, layout.ERROR_NUMBER, error);
            Atomics.add(words, layout.ANSWERS, 1);
            Atomics.notify(words, layout.ANSWERS);
        };

        /** Changes what the lock protects, and tells it to the threads that wait. */
        const change = (words: Int32Array, action: () => void): void => {
            while (Atomics.compareExchange(words, layout.LOCK, 0, 1) !== 0) {
                Atomics.wait(words, layout.LOCK, 1, 1000);
            }
            action();
            Atomics.store(words, layout.LOCK, 0);
            Atomics.notify(words, layout.LOCK, 1);
            Atomics.add(words, layout.ARRIVED, 1);
            Atomics.notify(words, layout.ARRIVED);
        };

        const finishClose = (words: Int32Array): void => {
            Atomics.store(words, layout.STATE, layout.CLOSED);
            Atomics.notify(words, layout.STATE);
            // For a thread that waits for an operation
            answer(words, layout.SOCKET_CLOSED);
            openSockets--;
            if (openSockets === 0) {
                clearInterval(keepAlive);
            }
        };

        /** Does the operations that the other threads ask for, until the socket is closed. */
        const listen = async (
            words: Int32Array,
            execute: (operation: number) => void,
            close: () => void,
        ): Promise<void> => {
            let requests = 0;
            for (;;) {
                await (Atomics as unknown as AsynchronousAtomics).waitAsync(words, layout.REQUESTS, requests).value;
                if (Atomics.load(words, layout.STATE) !== layout.OPEN) {
                    close();
                    return;
                }
                const current: number = Atomics.load(words, layout.REQUESTS);
                if (current !== requests) {
                    requests = current;
                    execute(words[layout.OPERATION]!);
                }
            }
        };

        const newConnection = (socket: Socket): Connection => {
            const connection: Connection = { socket, error: 0 };
            socket.on("error", (error: Error): void => {
                connection.error = numberOf(error);
            });
            return connection;
        };

        const serveConnection = (buffer: SharedArrayBuffer, accepted: Connection | null): void => {
            const words: Int32Array = wordsOf(buffer);
            const output: Uint8Array = new Uint8Array(buffer, 4 * layout.WORD_COUNT, layout.OUTPUT_CAPACITY);
            const queue: Uint8Array = new Uint8Array(
                buffer,
                4 * layout.WORD_COUNT + layout.OUTPUT_CAPACITY,
                layout.QUEUE_CAPACITY,
            );
            let connection: Connection | null = accepted;

            const finishInput = (state: number): void => {
                change(words, (): void => {
                    if (words[layout.INPUT_STATE] === 0) {
                        words[layout.INPUT_STATE] = state;
                    }
                });
            };

            /** Puts the bytes in the queue. While it has no room, the socket does not read more. */
            const deliver = async (socket: Socket, bytes: Uint8Array): Promise<void> => {
                let delivered = 0;
                socket.pause();
                while (delivered < bytes.length) {
                    let taken = 0;
                    let count = 0;
                    change(words, (): void => {
                        taken = Atomics.load(words, layout.TAKEN);
                        if (words[layout.INPUT_SHUTDOWN] !== 0) {
                            delivered = bytes.length;
                            return;
                        }
                        const size: number = words[layout.QUEUE_SIZE]!;
                        count = Math.min(bytes.length - delivered, layout.QUEUE_CAPACITY - size);
                        const tail: number = (words[layout.QUEUE_HEAD]! + size) % layout.QUEUE_CAPACITY;
                        const first: number = Math.min(count, layout.QUEUE_CAPACITY - tail);
                        queue.set(bytes.subarray(delivered, delivered + first), tail);
                        queue.set(bytes.subarray(delivered + first, delivered + count), 0);
                        words[layout.QUEUE_SIZE] = size + count;
                        delivered += count;
                    });
                    if (delivered < bytes.length) {
                        await (Atomics as unknown as AsynchronousAtomics).waitAsync(words, layout.TAKEN, taken).value;
                    }
                }
                socket.resume();
            };

            const startInput = (current: Connection): void => {
                const { socket } = current;
                const onEnd = (): void => finishInput(current.error === 0 ? layout.INPUT_END : current.error);
                socket.on("data", (bytes: Buffer): void => void deliver(socket, bytes));
                socket.on("end", onEnd);
                socket.on("close", onEnd);
                if (socket.destroyed) {
                    onEnd();
                } else {
                    socket.resume();
                }
            };

            const connectToServer = (): void => {
                const socket: Socket = connect({
                    host: addressOf(words[layout.TARGET_ADDRESS]!),
                    port: words[layout.TARGET_PORT]!,
                    allowHalfOpen: true,
                });
                const current: Connection = newConnection(socket);
                const onClose = (): void => answer(words, current.error);
                connection = current;
                socket.once("close", onClose);
                socket.once("connect", (): void => {
                    socket.off("close", onClose);
                    startInput(current);
                    answer(words, 0);
                });
            };

            const write = (current: Connection): void => {
                const bytes: Uint8Array = output.slice(0, words[layout.SEND_LENGTH]!);
                current.socket.write(bytes, (error: Error | null | undefined): void => {
                    if (error === null || error === undefined) {
                        answer(words, 0);
                    } else {
                        answer(words, current.error === 0 ? numberOf(error) : current.error);
                    }
                });
            };

            const execute = (operation: number): void => {
                if (operation === layout.CONNECT) {
                    connectToServer();
                } else if (connection === null || connection.socket.destroyed) {
                    const error: number = connection === null ? 0 : connection.error;
                    answer(words, error === 0 ? EPIPE : error);
                } else if (operation === layout.WRITE) {
                    write(connection);
                } else {
                    connection.socket.end((): void => answer(words, 0));
                }
            };

            const close = (): void => {
                if (connection === null || connection.socket.closed) {
                    finishClose(words);
                    return;
                }
                connection.socket.once("close", (): void => finishClose(words));
                connection.socket.destroy();
            };

            if (accepted !== null) {
                startInput(accepted);
                answer(words, 0);
            }
            void listen(words, execute, close);
        };

        const serveServer = (buffer: SharedArrayBuffer): void => {
            const words: Int32Array = wordsOf(buffer);
            const waiting: Connection[] = [];
            const server: Server = createServer({ allowHalfOpen: true, pauseOnConnect: true });
            server.on("connection", (socket: Socket): void => {
                waiting.push(newConnection(socket));
                change(words, (): void => {
                    words[layout.QUEUE_SIZE] = words[layout.QUEUE_SIZE]! + 1;
                });
            });

            const bind = (): void => {
                const onError = (error: Error): void => answer(words, numberOf(error));
                server.once("error", onError);
                server.once("listening", (): void => {
                    server.off("error", onError);
                    server.on("error", (): void => {});
                    Atomics.store(words, layout.LOCAL_PORT, (server.address() as { port: number }).port);
                    answer(words, 0);
                });
                server.listen({
                    host: addressOf(words[layout.TARGET_ADDRESS]!),
                    port: words[layout.TARGET_PORT]!,
                    backlog: words[layout.BACKLOG]!,
                });
            };

            const close = (): void => {
                for (const connection of waiting) {
                    connection.socket.destroy();
                }
                // The accepted connections are still open: it does not wait for them
                server.close();
                finishClose(words);
            };

            parentPort!.on("message", (accepted: SharedArrayBuffer): void => {
                openSockets++;
                serveConnection(accepted, waiting.shift()!);
            });
            parentPort!.unref();
            void listen(words, bind, close);
        };

        if (isServer) {
            serveServer(firstBuffer);
        } else {
            serveConnection(firstBuffer, null);
        }
    };
}
