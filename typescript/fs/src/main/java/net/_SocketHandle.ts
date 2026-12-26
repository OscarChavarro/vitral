import { getSystemErrorMap } from "node:util";
import type { Worker } from "node:worker_threads";

import { SharedCondition } from "@vitral/base/java/concurrent/SharedCondition";
import { SharedLock } from "@vitral/base/java/concurrent/SharedLock";
import type { InetAddress } from "@vitral/base/java/net/InetAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";
import { SocketTimeoutException } from "@vitral/base/java/net/SocketTimeoutException";

import { _SocketMemory } from "./_SocketMemory.js";
import { _SocketWorker } from "./_SocketWorker.js";

const LAYOUT = _SocketMemory.LAYOUT;

/**
What `Socket` and `ServerSocket` do with the TCP socket of a worker thread,
which is the counterpart of the descriptor of the system in the other ports.
Each thread that uses a `Socket` has its own handle over the same shared
memory.
*/
export class _SocketHandle {
    private static readonly WAIT_MILLISECONDS: number = 1000;
    private static readonly EPIPE: number = -32;

    private readonly memory: _SocketMemory;
    private readonly words: Int32Array;
    /** Protects the state of the input and the queue. */
    private readonly lock: SharedLock;
    /** The condition of the threads that wait for a change in them. */
    private readonly arrived: SharedCondition;
    /** Held by the thread that asks the worker for an operation. */
    private readonly operationLock: SharedLock;

    public constructor(memory: _SocketMemory) {
        const period: number = _SocketHandle.WAIT_MILLISECONDS;
        this.memory = memory;
        this.words = memory.getWords();
        this.lock = new SharedLock(this.words, LAYOUT.LOCK, period);
        this.arrived = new SharedCondition(this.words, LAYOUT.ARRIVED, this.lock, period);
        this.operationLock = new SharedLock(this.words, LAYOUT.OPERATION_LOCK, period);
    }

    /** @return the message of the error, which is a negative number of the system or `SOCKET_CLOSED` */
    public static messageOf(error: number): string {
        if (error === LAYOUT.SOCKET_CLOSED) {
            return "Socket closed";
        }
        const message: string = getSystemErrorMap().get(error)?.[1] ?? "unknown error";
        return message.charAt(0).toUpperCase() + message.substring(1);
    }

    /**
    Blocks until the worker does the operation.
    @param prepare writes the arguments of the operation
    @return 0, the negative number of an error of the system, or
    `SOCKET_CLOSED`
    */
    private execute(operation: number, prepare: () => void): number {
        this.operationLock.lock();
        try {
            if (this.isClosed()) {
                return LAYOUT.SOCKET_CLOSED;
            }
            prepare();
            const answers: number = Atomics.load(this.words, LAYOUT.ANSWERS);
            Atomics.store(this.words, LAYOUT.OPERATION, operation);
            Atomics.add(this.words, LAYOUT.REQUESTS, 1);
            Atomics.notify(this.words, LAYOUT.REQUESTS);
            this.awaitAnswer(answers);
            return this.isClosed() ? LAYOUT.SOCKET_CLOSED : Atomics.load(this.words, LAYOUT.ERROR_NUMBER);
        } finally {
            this.operationLock.unlock();
        }
    }

    /** @param answers the number of answers before the operation */
    private awaitAnswer(answers: number): void {
        while (
            Atomics.load(this.words, LAYOUT.ANSWERS) === answers &&
            Atomics.load(this.words, LAYOUT.STATE) !== LAYOUT.CLOSED
        ) {
            Atomics.wait(this.words, LAYOUT.ANSWERS, answers, _SocketHandle.WAIT_MILLISECONDS);
        }
    }

    private setTarget(address: InetAddress, port: number): void {
        this.words[LAYOUT.TARGET_ADDRESS] = new Int32Array(Uint8Array.from(address.getAddress()).buffer)[0]!;
        this.words[LAYOUT.TARGET_PORT] = port;
    }

    /** @return 0 or the error */
    public connect(address: InetAddress, port: number): number {
        return this.execute(LAYOUT.CONNECT, (): void => this.setTarget(address, port));
    }

    /** @return 0 or the error */
    public listen(address: InetAddress, port: number, backlog: number): number {
        return this.execute(LAYOUT.LISTEN, (): void => {
            this.setTarget(address, port);
            this.words[LAYOUT.BACKLOG] = backlog;
        });
    }

    /**
    Called with the lock taken. Waits until the queue is not empty, the input
    ends or the socket is closed.
    @throws SocketTimeoutException when the time of `setTimeout` ends
    */
    private awaitQueue(timeoutMessage: string): void {
        const timeout: number = Atomics.load(this.words, LAYOUT.TIMEOUT);
        let left: number = timeout * 1_000_000;
        while (
            this.words[LAYOUT.QUEUE_SIZE] === 0 &&
            this.words[LAYOUT.INPUT_STATE] === 0 &&
            this.words[LAYOUT.INPUT_SHUTDOWN] === 0 &&
            !this.isClosed()
        ) {
            if (timeout === 0) {
                this.arrived.await();
            } else if (left > 0) {
                left = this.arrived.awaitNanos(left);
            } else {
                throw new SocketTimeoutException(timeoutMessage);
            }
        }
    }

    /**
    Waits until a client connects.
    @param worker the thread of this server
    @return the memory of the connection
    @throws SocketTimeoutException when the time of `setTimeout` ends
    @throws SocketException if the socket is closed
    */
    public accept(worker: Worker): _SocketMemory {
        this.lock.lock();
        try {
            this.awaitQueue("Accept timed out");
            if (this.isClosed()) {
                throw new SocketException("Socket closed");
            }
            this.words[LAYOUT.QUEUE_SIZE] = this.words[LAYOUT.QUEUE_SIZE]! - 1;
        } finally {
            this.lock.unlock();
        }
        const accepted: _SocketMemory = new _SocketMemory();
        worker.postMessage(accepted.getBuffer());
        new _SocketHandle(accepted).awaitAnswer(0);
        return accepted;
    }

    /**
    Waits until there are bytes, and takes the ones that fit in the target.
    @return the number of bytes, or -1 at the end of the input
    @throws SocketTimeoutException when the time of `setTimeout` ends
    @throws SocketException if the socket is closed or the connection failed
    */
    public read(target: Uint8Array): number {
        this.lock.lock();
        try {
            this.awaitQueue("Read timed out");
            if (this.isClosed()) {
                throw new SocketException("Socket closed");
            }
            if (this.words[LAYOUT.INPUT_SHUTDOWN] !== 0) {
                return -1;
            }
            const count: number = Math.min(target.length, this.words[LAYOUT.QUEUE_SIZE]!);
            if (count === 0) {
                const state: number = this.words[LAYOUT.INPUT_STATE]!;
                if (state !== LAYOUT.INPUT_END) {
                    throw new SocketException(_SocketHandle.messageOf(state));
                }
                return -1;
            }
            const head: number = this.words[LAYOUT.QUEUE_HEAD]!;
            const first: number = Math.min(count, LAYOUT.QUEUE_CAPACITY - head);
            target.set(this.memory.getQueue().subarray(head, head + first));
            target.set(this.memory.getQueue().subarray(0, count - first), first);
            this.take(count);
            return count;
        } finally {
            this.lock.unlock();
        }
    }

    /** Called with the lock taken. */
    private take(count: number): void {
        this.words[LAYOUT.QUEUE_HEAD] = (this.words[LAYOUT.QUEUE_HEAD]! + count) % LAYOUT.QUEUE_CAPACITY;
        this.words[LAYOUT.QUEUE_SIZE] = this.words[LAYOUT.QUEUE_SIZE]! - count;
        Atomics.add(this.words, LAYOUT.TAKEN, 1);
        Atomics.notify(this.words, LAYOUT.TAKEN);
    }

    /** @return the bytes that can be read without waiting */
    public available(): number {
        return this.isInputShutdown() ? 0 : Atomics.load(this.words, LAYOUT.QUEUE_SIZE);
    }

    /**
    Waits until the system takes all the bytes.
    @throws SocketException if the socket is closed or the connection failed
    */
    public write(bytes: Uint8Array): void {
        for (let i = 0; i < bytes.length; i += LAYOUT.OUTPUT_CAPACITY) {
            const part: Uint8Array = bytes.subarray(i, i + LAYOUT.OUTPUT_CAPACITY);
            const error: number = this.isOutputShutdown()
                ? _SocketHandle.EPIPE
                : this.execute(LAYOUT.WRITE, (): void => {
                      this.memory.getOutput().set(part);
                      this.words[LAYOUT.SEND_LENGTH] = part.length;
                  });
            if (error !== 0) {
                throw new SocketException(_SocketHandle.messageOf(error));
            }
        }
    }

    /** Ends the reads that wait, and loses the bytes that were not read. */
    public shutdownInput(): void {
        this.lock.lock();
        Atomics.store(this.words, LAYOUT.INPUT_SHUTDOWN, 1);
        this.take(this.words[LAYOUT.QUEUE_SIZE]!);
        this.arrived.signalAll();
        this.lock.unlock();
    }

    public shutdownOutput(): void {
        this.execute(LAYOUT.SHUTDOWN_OUTPUT, (): void => {
            Atomics.store(this.words, LAYOUT.OUTPUT_SHUTDOWN, 1);
        });
    }

    public isInputShutdown(): boolean {
        return Atomics.load(this.words, LAYOUT.INPUT_SHUTDOWN) !== 0;
    }

    public isOutputShutdown(): boolean {
        return Atomics.load(this.words, LAYOUT.OUTPUT_SHUTDOWN) !== 0;
    }

    /** @param timeout milliseconds, or 0 to wait without limit */
    public setTimeout(timeout: number): void {
        Atomics.store(this.words, LAYOUT.TIMEOUT, timeout);
    }

    /** @return the port of a server */
    public getLocalPort(): number {
        return Atomics.load(this.words, LAYOUT.LOCAL_PORT);
    }

    public isClosed(): boolean {
        return Atomics.load(this.words, LAYOUT.STATE) !== LAYOUT.OPEN;
    }

    /** @return what another thread needs to use this socket */
    public getSharedMemory(): SharedArrayBuffer {
        return this.memory.getBuffer();
    }

    /** Ends the operations in progress. Nothing happens when it is closed already. */
    public close(): void {
        if (Atomics.compareExchange(this.words, LAYOUT.STATE, LAYOUT.OPEN, LAYOUT.CLOSING) !== LAYOUT.OPEN) {
            return;
        }
        this.lock.lock();
        this.arrived.signalAll();
        this.lock.unlock();
        // It does not take the operation lock: a write may wait with it
        Atomics.add(this.words, LAYOUT.REQUESTS, 1);
        Atomics.notify(this.words, LAYOUT.REQUESTS);
        while (Atomics.load(this.words, LAYOUT.STATE) !== LAYOUT.CLOSED) {
            Atomics.wait(this.words, LAYOUT.STATE, LAYOUT.CLOSING);
        }
    }
}
