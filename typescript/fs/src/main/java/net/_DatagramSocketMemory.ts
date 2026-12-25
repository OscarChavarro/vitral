/**
Shared memory between the threads that use a `DatagramSocket` or a
`DatagramChannel` (through `_DatagramSocketHandle`) and the worker thread that owns the socket of Node (`_DatagramSocketWorker`): the state of the
socket, the operation requested to the worker, and the datagrams that arrived.
*/
export class _DatagramSocketMemory {
    public static readonly LAYOUT = {
        // Positions of the words. `LOCK` protects the state and the queue of
        // datagrams, and `ARRIVED` is the condition of the threads that wait
        // for a change in them. Every word of a new socket is 0.
        LOCK: 0,
        ARRIVED: 1,
        CLOSED: 2,
        NON_BLOCKING: 3,
        /** 0 until the socket is bound */
        LOCAL_PORT: 4,
        LOCAL_ADDRESS: 5,
        QUEUE_HEAD: 6,
        QUEUE_SIZE: 7,
        RECEIVE_LOCK: 8,
        // The thread that takes `OPERATION_LOCK` writes the operation and its
        // arguments, increments `REQUESTS`, and waits until the worker writes
        // `ERROR_NUMBER` (0 if there is none, or the negative one of the
        // system) and increments `ANSWERS`.
        OPERATION_LOCK: 9,
        OPERATION: 10,
        REQUESTS: 11,
        ANSWERS: 12,
        ERROR_NUMBER: 13,
        SEND_LENGTH: 14,
        TARGET_ADDRESS: 15,
        TARGET_PORT: 16,
        BROADCAST: 17,
        WORD_COUNT: 18,

        // Values of `OPERATION`
        BIND: 1,
        SEND: 2,
        SET_BROADCAST: 3,
        CLOSE: 4,

        /** Each datagram of the queue goes after its length, address and port, of 4 bytes each one. */
        HEADER_LENGTH: 12,
        /** The most data that a datagram can have. */
        MAXIMUM_LENGTH: 65507,
        /** In bytes. As in the buffer of the system, the datagrams that do not fit are lost. */
        QUEUE_CAPACITY: 262144,
    } as const;

    private readonly buffer: SharedArrayBuffer;
    private readonly words: Int32Array;
    /** Data of the datagram to send. */
    private readonly output: Uint8Array;
    /** Circular queue of the datagrams that arrived. */
    private readonly queue: Uint8Array;

    /** @param buffer the memory of an existing socket, or nothing for a new one */
    public constructor(buffer?: SharedArrayBuffer) {
        const { WORD_COUNT, MAXIMUM_LENGTH, QUEUE_CAPACITY } = _DatagramSocketMemory.LAYOUT;
        this.buffer = buffer ?? new SharedArrayBuffer(4 * WORD_COUNT + MAXIMUM_LENGTH + QUEUE_CAPACITY);
        this.words = new Int32Array(this.buffer, 0, WORD_COUNT);
        this.output = new Uint8Array(this.buffer, 4 * WORD_COUNT, MAXIMUM_LENGTH);
        this.queue = new Uint8Array(this.buffer, 4 * WORD_COUNT + MAXIMUM_LENGTH, QUEUE_CAPACITY);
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
