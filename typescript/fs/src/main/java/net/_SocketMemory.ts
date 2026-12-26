/**
Shared memory between the threads that use a `Socket` or a `ServerSocket`
(through `_SocketHandle`) and the worker thread that owns the socket of Node
(`_SocketWorker`): the state of the socket, the operation requested to the
worker, and the bytes that arrived.
*/
export class _SocketMemory {
    public static readonly LAYOUT = {
        // Positions of the words. `LOCK` protects the state of the input and
        // the queue, and `ARRIVED` is the condition of the threads that wait
        // for a change in them. Every word of a new socket is 0.
        LOCK: 0,
        ARRIVED: 1,
        /** One of the values `OPEN`, `CLOSING` (asked to the worker) and `CLOSED` */
        STATE: 2,
        /** 0 while it is open, `INPUT_END`, or the negative number of the error of the system that ended it */
        INPUT_STATE: 3,
        INPUT_SHUTDOWN: 4,
        OUTPUT_SHUTDOWN: 5,
        QUEUE_HEAD: 6,
        /** Bytes of the queue, or connections that wait for `accept` */
        QUEUE_SIZE: 7,
        /** Incremented when bytes are taken out of the queue */
        TAKEN: 8,
        /** Milliseconds of `setSoTimeout` */
        TIMEOUT: 9,
        // The thread that takes `OPERATION_LOCK` writes the operation and its
        // arguments, increments `REQUESTS`, and waits until the worker writes
        // `ERROR_NUMBER` (0 if there is none, the negative one of the system,
        // or `SOCKET_CLOSED`) and increments `ANSWERS`.
        OPERATION_LOCK: 10,
        OPERATION: 11,
        REQUESTS: 12,
        ANSWERS: 13,
        ERROR_NUMBER: 14,
        SEND_LENGTH: 15,
        TARGET_ADDRESS: 16,
        TARGET_PORT: 17,
        BACKLOG: 18,
        LOCAL_PORT: 19,
        WORD_COUNT: 20,

        // Values of `STATE`
        OPEN: 0,
        CLOSING: 1,
        CLOSED: 2,

        INPUT_END: 1,
        SOCKET_CLOSED: 1,

        // Values of `OPERATION`
        CONNECT: 1,
        LISTEN: 2,
        WRITE: 3,
        SHUTDOWN_OUTPUT: 4,

        /** In bytes: what one `WRITE` can have */
        OUTPUT_CAPACITY: 65536,
        /** In bytes. When the queue is full, the other side waits. */
        QUEUE_CAPACITY: 65536,
    } as const;

    private readonly buffer: SharedArrayBuffer;
    private readonly words: Int32Array;
    /** Bytes to write. */
    private readonly output: Uint8Array;
    /** Circular queue of the bytes that arrived. */
    private readonly queue: Uint8Array;

    /** @param buffer the memory of an existing socket, or nothing for a new one */
    public constructor(buffer?: SharedArrayBuffer) {
        const { WORD_COUNT, OUTPUT_CAPACITY, QUEUE_CAPACITY } = _SocketMemory.LAYOUT;
        this.buffer = buffer ?? new SharedArrayBuffer(4 * WORD_COUNT + OUTPUT_CAPACITY + QUEUE_CAPACITY);
        this.words = new Int32Array(this.buffer, 0, WORD_COUNT);
        this.output = new Uint8Array(this.buffer, 4 * WORD_COUNT, OUTPUT_CAPACITY);
        this.queue = new Uint8Array(this.buffer, 4 * WORD_COUNT + OUTPUT_CAPACITY, QUEUE_CAPACITY);
    }

    public getBuffer(): SharedArrayBuffer {
        return this.buffer;
    }

    public getWords(): Int32Array {
        return this.words;
    }

    public getOutput(): Uint8Array {
        return this.output;
    }

    public getQueue(): Uint8Array {
        return this.queue;
    }
}
