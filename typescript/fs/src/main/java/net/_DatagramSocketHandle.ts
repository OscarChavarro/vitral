import { getSystemErrorMap } from "node:util";

import { SharedCondition } from "@vitral/base/java/concurrent/SharedCondition";
import { SharedLock } from "@vitral/base/java/concurrent/SharedLock";
import { InetAddress } from "@vitral/base/java/net/InetAddress";

import { _DatagramSocketMemory } from "./_DatagramSocketMemory.js";
import { _DatagramSocketWorker } from "./_DatagramSocketWorker.js";

const LAYOUT = _DatagramSocketMemory.LAYOUT;

/** A datagram taken from the queue: the bytes that were copied, and its sender. */
interface ReceivedDatagram {
    readonly length: number;
    readonly address: InetAddress;
    readonly port: number;
}

/**
What `DatagramSocket` and `DatagramChannel` do with the UDP socket of a worker
thread, which is the counterpart of the descriptor of the system in the other
ports. Each thread that uses the socket has its own handle over the same
shared memory.

An error is the negative number of the system, or 0.
*/
export class _DatagramSocketHandle {
    private static readonly WAIT_MILLISECONDS: number = 1000;

    private readonly memory: _DatagramSocketMemory;
    /** Protects the state and the queue of datagrams. */
    private readonly lock: SharedLock;
    /** The condition of the threads that wait for a change in them. */
    private readonly arrived: SharedCondition;
    /** Held by the thread that asks the worker for an operation. */
    private readonly operationLock: SharedLock;
    /** Held by the operations that receive from a `DatagramChannel`. */
    private readonly receiveLock: SharedLock;

    /** @param buffer the shared memory of a socket of another thread, or nothing for a new one */
    public constructor(buffer?: SharedArrayBuffer) {
        const period: number = _DatagramSocketHandle.WAIT_MILLISECONDS;
        this.memory = new _DatagramSocketMemory(buffer);
        const words: Int32Array = this.memory.getWords();
        this.lock = new SharedLock(words, LAYOUT.LOCK, period);
        this.arrived = new SharedCondition(words, LAYOUT.ARRIVED, this.lock, period);
        this.operationLock = new SharedLock(words, LAYOUT.OPERATION_LOCK, period);
        this.receiveLock = new SharedLock(words, LAYOUT.RECEIVE_LOCK, period);
        if (buffer === undefined) {
            _DatagramSocketWorker.start(this.memory);
        }
    }

    /** @return the message of the system for the error */
    public static messageOf(error: number): string {
        const message: string = getSystemErrorMap().get(error)?.[1] ?? "unknown error";
        return message.charAt(0).toUpperCase() + message.substring(1);
    }

    /** @return the name of the error in the system, such as `EADDRINUSE` */
    public static nameOf(error: number): string {
        return getSystemErrorMap().get(error)?.[0] ?? "";
    }

    /**
    Called with the operation lock taken. Blocks until the worker does the
    operation.
    */
    private execute(operation: number): number {
        const words: Int32Array = this.memory.getWords();
        const answers: number = Atomics.load(words, LAYOUT.ANSWERS);
        Atomics.store(words, LAYOUT.OPERATION, operation);
        Atomics.add(words, LAYOUT.REQUESTS, 1);
        Atomics.notify(words, LAYOUT.REQUESTS);
        while (Atomics.load(words, LAYOUT.ANSWERS) === answers) {
            Atomics.wait(words, LAYOUT.ANSWERS, answers);
        }
        return Atomics.load(words, LAYOUT.ERROR_NUMBER);
    }

    private setTarget(address: InetAddress, port: number): void {
        this.memory.getWords()[LAYOUT.TARGET_ADDRESS] = new Int32Array(address.getAddress().buffer)[0]!;
        this.memory.getWords()[LAYOUT.TARGET_PORT] = port;
    }

    /** Called with the operation lock taken. */
    public bind(address: InetAddress, port: number): number {
        this.setTarget(address, port);
        return this.execute(LAYOUT.BIND);
    }

    /** Called with the operation lock taken. Before the socket is bound, it only takes note of the option. */
    public setBroadcast(enabled: boolean): number {
        this.memory.getWords()[LAYOUT.BROADCAST] = enabled ? 1 : 0;
        return this.isBound() ? this.execute(LAYOUT.SET_BROADCAST) : 0;
    }

    /** Called with the operation lock taken, and no more than `MAXIMUM_LENGTH` bytes. */
    public send(data: Uint8Array, address: InetAddress, port: number): number {
        this.memory.getOutput().set(data);
        this.memory.getWords()[LAYOUT.SEND_LENGTH] = data.length;
        this.setTarget(address, port);
        return this.execute(LAYOUT.SEND);
    }

    /** Called with the lock taken. */
    public hasDatagram(): boolean {
        return this.memory.getWords()[LAYOUT.QUEUE_SIZE] !== 0;
    }

    /**
    Called with the lock taken, when there is a datagram. Takes it out of the
    queue; what does not fit in the target is lost.
    */
    public takeDatagram(target: Uint8Array): ReceivedDatagram {
        const words: Int32Array = this.memory.getWords();
        const head: number = words[LAYOUT.QUEUE_HEAD]!;
        const headerBytes: Uint8Array = new Uint8Array(LAYOUT.HEADER_LENGTH);
        this.load(headerBytes, head);
        const header: Int32Array = new Int32Array(headerBytes.buffer);
        const length: number = header[0]!;
        const received: number = Math.min(length, target.length);
        this.load(target.subarray(0, received), head + headerBytes.length);
        words[LAYOUT.QUEUE_HEAD] = (head + headerBytes.length + length) % LAYOUT.QUEUE_CAPACITY;
        words[LAYOUT.QUEUE_SIZE] = words[LAYOUT.QUEUE_SIZE]! - headerBytes.length - length;
        return { length: received, address: InetAddress.getByAddress(headerBytes.subarray(4, 8)), port: header[2]! };
    }

    /** Copies the bytes of the circular queue that start at the position. */
    private load(target: Uint8Array, position: number): void {
        const start: number = position % LAYOUT.QUEUE_CAPACITY;
        const first: number = Math.min(target.length, LAYOUT.QUEUE_CAPACITY - start);
        target.set(this.memory.getQueue().subarray(start, start + first));
        target.set(this.memory.getQueue().subarray(0, target.length - first), first);
    }

    public isBound(): boolean {
        return this.getLocalPort() !== 0;
    }

    /** @return the port of the socket, or 0 when it is not bound */
    public getLocalPort(): number {
        return Atomics.load(this.memory.getWords(), LAYOUT.LOCAL_PORT);
    }

    /** @return the address of the socket, when it is bound */
    public getLocalAddress(): InetAddress {
        const address: Int32Array = Int32Array.of(Atomics.load(this.memory.getWords(), LAYOUT.LOCAL_ADDRESS));
        return InetAddress.getByAddress(new Uint8Array(address.buffer));
    }

    public isBlocking(): boolean {
        return Atomics.load(this.memory.getWords(), LAYOUT.NON_BLOCKING) === 0;
    }

    public setBlocking(blocking: boolean): void {
        Atomics.store(this.memory.getWords(), LAYOUT.NON_BLOCKING, blocking ? 0 : 1);
    }

    public isClosed(): boolean {
        return Atomics.load(this.memory.getWords(), LAYOUT.CLOSED) !== 0;
    }

    /** @return what another thread needs to use this socket */
    public getSharedMemory(): SharedArrayBuffer {
        return this.memory.getBuffer();
    }

    /** Ends the operations that wait for a datagram, and the worker. Nothing happens when it is closed already. */
    public close(): void {
        this.operationLock.lock();
        if (!this.isClosed()) {
            this.lock.lock();
            Atomics.store(this.memory.getWords(), LAYOUT.CLOSED, 1);
            this.arrived.signalAll();
            this.lock.unlock();
            this.execute(LAYOUT.CLOSE);
        }
        this.operationLock.unlock();
    }

    public getLock(): SharedLock {
        return this.lock;
    }

    public getArrived(): SharedCondition {
        return this.arrived;
    }

    public getOperationLock(): SharedLock {
        return this.operationLock;
    }

    public getReceiveLock(): SharedLock {
        return this.receiveLock;
    }
}
