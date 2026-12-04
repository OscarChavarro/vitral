import { getSystemErrorMap } from "node:util";

import { SharedCondition } from "@vitral/base/java/concurrent/SharedCondition";
import { SharedLock } from "@vitral/base/java/concurrent/SharedLock";
import { CLOSEABLE, type Closeable } from "@vitral/base/java/io/Closeable";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { BindException } from "@vitral/base/java/net/BindException";
import { DatagramPacket } from "@vitral/base/java/net/DatagramPacket";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";

import { _DatagramSocketMemory } from "./_DatagramSocketMemory.js";
import { _DatagramSocketWorker } from "./_DatagramSocketWorker.js";
import { _NodeHostNameResolver } from "./_NodeHostNameResolver.js";

const LAYOUT = _DatagramSocketMemory.LAYOUT;

_NodeHostNameResolver.install();

/**
Emulation of `java.net.DatagramSocket`: sends and receives UDP datagrams
through a local port. As in Java, its operations block the calling thread, it
may send to the broadcast address, and `close` ends the operations in progress.

As in Java, it can be used from several threads (for example, one blocked in
`receive` while others call `send`). The threads of Node do not share objects:
a worker gives the result of `getSharedMemory` to the constructor to use the
same socket.

Deviation from Java: IPv4 only.
*/
export class DatagramSocket implements Closeable {
    public static readonly [CLOSEABLE] = true;

    private static readonly WAIT_MILLISECONDS: number = 1000;

    private readonly memory: _DatagramSocketMemory;
    private readonly lock: SharedLock;
    private readonly arrived: SharedCondition;
    private readonly operationLock: SharedLock;

    /**
    @param port local port, 0 (the default) for any free one; or the shared
    memory of a socket of another thread
    @throws BindException if the port can not be used
    @throws SocketException if the socket can not be created
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    public constructor(port: number | SharedArrayBuffer = 0) {
        const period: number = DatagramSocket.WAIT_MILLISECONDS;
        this.memory = new _DatagramSocketMemory(typeof port === "number" ? undefined : port);
        this.lock = new SharedLock(this.memory.words, LAYOUT.LOCK, period);
        this.arrived = new SharedCondition(this.memory.words, LAYOUT.ARRIVED, this.lock, period);
        this.operationLock = new SharedLock(this.memory.words, LAYOUT.OPERATION_LOCK, period);
        if (typeof port === "number") {
            this.open(port);
        }
    }

    private open(port: number): void {
        if (port < 0 || port > 0xffff) {
            throw new IllegalArgumentException("port out of range:" + port);
        }
        const words: Int32Array = this.memory.words;
        _DatagramSocketWorker.start(port, this.memory);
        while (Atomics.load(words, LAYOUT.STATE) === LAYOUT.OPENING) {
            Atomics.wait(words, LAYOUT.STATE, LAYOUT.OPENING);
        }
        if (Atomics.load(words, LAYOUT.STATE) === LAYOUT.FAILED) {
            throw new BindException(DatagramSocket.messageOf(Atomics.load(words, LAYOUT.ERROR_NUMBER)));
        }
    }

    /** @return the message of the system for the negative error number */
    private static messageOf(error: number): string {
        const message: string = getSystemErrorMap().get(error)?.[1] ?? "unknown error";
        return message.charAt(0).toUpperCase() + message.substring(1);
    }

    /**
    Called with the operation lock taken. Blocks until the worker does the
    operation.
    @return 0, or the negative number of the error
    */
    private execute(operation: number): number {
        const words: Int32Array = this.memory.words;
        const answers: number = Atomics.load(words, LAYOUT.ANSWERS);
        Atomics.store(words, LAYOUT.OPERATION, operation);
        Atomics.add(words, LAYOUT.REQUESTS, 1);
        Atomics.notify(words, LAYOUT.REQUESTS);
        while (Atomics.load(words, LAYOUT.ANSWERS) === answers) {
            Atomics.wait(words, LAYOUT.ANSWERS, answers);
        }
        return Atomics.load(words, LAYOUT.ERROR_NUMBER);
    }

    /**
    @throws IllegalArgumentException if the packet has no address
    @throws SocketException if the socket is closed or the packet can not be
    sent
    */
    public send(packet: DatagramPacket): void {
        const address: InetAddress | null = packet.getAddress();
        if (address === null) {
            throw new IllegalArgumentException("Address not set");
        }
        if (this.isClosed()) {
            throw new SocketException("Socket closed");
        }
        const length: number = packet.getLength();
        if (length > LAYOUT.MAXIMUM_LENGTH) {
            throw new SocketException("Message too long");
        }

        const words: Int32Array = this.memory.words;
        let error = 0;
        this.operationLock.lock();
        // Another thread may have closed it
        const usable = !this.isClosed();
        if (usable) {
            this.memory.output.set(packet.getData().subarray(packet.getOffset(), packet.getOffset() + length));
            words[LAYOUT.SEND_LENGTH] = length;
            words[LAYOUT.SEND_ADDRESS] = new Int32Array(address.getAddress().buffer)[0]!;
            words[LAYOUT.SEND_PORT] = packet.getPort();
            error = this.execute(LAYOUT.SEND);
        }
        this.operationLock.unlock();

        if (!usable) {
            throw new SocketException("Socket closed");
        }
        if (error !== 0) {
            throw new SocketException(DatagramSocket.messageOf(error));
        }
    }

    /**
    Blocks until a datagram arrives, and stores its data, length and sender in
    the packet. What does not fit in the packet is lost.
    @throws SocketException if the socket is closed, also while it waits
    */
    public receive(packet: DatagramPacket): void {
        const words: Int32Array = this.memory.words;
        this.lock.lock();
        while (!this.isClosed() && words[LAYOUT.QUEUE_SIZE] === 0) {
            this.arrived.await();
        }
        if (this.isClosed()) {
            this.lock.unlock();
            throw new SocketException("Socket closed");
        }

        const head: number = words[LAYOUT.QUEUE_HEAD]!;
        const headerBytes: Uint8Array = new Uint8Array(LAYOUT.HEADER_LENGTH);
        this.load(headerBytes, head);
        const header: Int32Array = new Int32Array(headerBytes.buffer);
        const length: number = header[0]!;
        const received: number = Math.min(length, packet._getBufferLength());
        this.load(
            packet.getData().subarray(packet.getOffset(), packet.getOffset() + received),
            head + headerBytes.length,
        );
        words[LAYOUT.QUEUE_HEAD] = (head + headerBytes.length + length) % LAYOUT.QUEUE_CAPACITY;
        words[LAYOUT.QUEUE_SIZE] = words[LAYOUT.QUEUE_SIZE]! - headerBytes.length - length;
        this.lock.unlock();

        packet._setReceived(received, InetAddress.getByAddress(headerBytes.subarray(4, 8)), header[2]!);
    }

    /** Copies the bytes of the circular queue that start at the position. */
    private load(target: Uint8Array, position: number): void {
        const start: number = position % LAYOUT.QUEUE_CAPACITY;
        const first: number = Math.min(target.length, LAYOUT.QUEUE_CAPACITY - start);
        target.set(this.memory.queue.subarray(start, start + first));
        target.set(this.memory.queue.subarray(0, target.length - first), first);
    }

    /** @return the port of the socket, or -1 if it is closed */
    public getLocalPort(): number {
        return this.isClosed() ? -1 : Atomics.load(this.memory.words, LAYOUT.LOCAL_PORT);
    }

    public isClosed(): boolean {
        return Atomics.load(this.memory.words, LAYOUT.STATE) === LAYOUT.CLOSED;
    }

    /** @return what another thread needs to use this socket */
    public getSharedMemory(): SharedArrayBuffer {
        return this.memory.buffer;
    }

    public close(): void {
        this.operationLock.lock();
        if (!this.isClosed()) {
            this.lock.lock();
            Atomics.store(this.memory.words, LAYOUT.STATE, LAYOUT.CLOSED);
            this.arrived.signalAll();
            this.lock.unlock();
            this.execute(LAYOUT.CLOSE);
        }
        this.operationLock.unlock();
    }
}
