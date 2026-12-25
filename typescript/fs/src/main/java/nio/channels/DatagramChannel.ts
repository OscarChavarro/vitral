import { CLOSEABLE, type Closeable } from "@vitral/base/java/io/Closeable";
import { UnsupportedOperationException } from "@vitral/base/java/lang/UnsupportedOperationException";
import { BindException } from "@vitral/base/java/net/BindException";
import { InetSocketAddress } from "@vitral/base/java/net/InetSocketAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";
import type { SocketOption } from "@vitral/base/java/net/SocketOption";
import { StandardSocketOptions } from "@vitral/base/java/net/StandardSocketOptions";
import type { ByteBuffer } from "@vitral/base/java/nio/ByteBuffer";
import { AlreadyBoundException } from "@vitral/base/java/nio/channels/AlreadyBoundException";
import { AsynchronousCloseException } from "@vitral/base/java/nio/channels/AsynchronousCloseException";
import { ClosedChannelException } from "@vitral/base/java/nio/channels/ClosedChannelException";

import { _DatagramSocketHandle } from "../../net/_DatagramSocketHandle.js";
import { _DatagramSocketMemory } from "../../net/_DatagramSocketMemory.js";

/**
Emulation of `java.nio.channels.DatagramChannel`, the part that sends and
receives UDP datagrams without a connection. As in Java, it is made in
blocking mode, without a local address (the first operation binds it to any
free port) and without permission to send to a broadcast address
(`StandardSocketOptions`); it can be used from several threads (one that
receives and another that sends do not wait for each other), and `close` ends
the operations that are blocked in others. The threads of Node do not share
objects: a worker gives the result of `getSharedMemory` to `open` to use the
same channel.

Deviations from Java: IPv4 only, so `open()` is
`open(StandardProtocolFamily.INET)`. The socket of Node belongs to another
thread, so a datagram takes a moment from its arrival to the system until
`receive` finds it in non-blocking mode, and `send` always waits until the
system takes the datagram, so it never returns 0 for lack of room.
*/
export class DatagramChannel implements Closeable {
    public static readonly [CLOSEABLE] = true;

    private readonly handle: _DatagramSocketHandle;

    private constructor(memory?: SharedArrayBuffer) {
        this.handle = new _DatagramSocketHandle(memory);
    }

    /** @param memory the shared memory of a channel of another thread, or nothing for a new channel */
    public static open(memory?: SharedArrayBuffer): DatagramChannel {
        return new DatagramChannel(memory);
    }

    /** The exception of an error of the system, as `sun.nio.ch.Net` gives it. */
    private static exceptionOf(error: number): SocketException {
        const message: string = _DatagramSocketHandle.messageOf(error);
        switch (_DatagramSocketHandle.nameOf(error)) {
            case "EADDRINUSE":
            case "EADDRNOTAVAIL":
            case "EACCES":
                return new BindException(message);
            default:
                return new SocketException(message);
        }
    }

    private ensureOpen(): void {
        if (this.handle.isClosed()) {
            throw new ClosedChannelException();
        }
    }

    /** Called with the operation lock taken. */
    private bindInternal(local: InetSocketAddress): void {
        const error: number = this.handle.bind(local.getAddress(), local.getPort());
        if (error !== 0) {
            throw DatagramChannel.exceptionOf(error);
        }
    }

    /** Called with the operation lock taken, before an operation that sends or receives. */
    private beginUse(): void {
        if (this.handle.isClosed() && this.handle.isBlocking()) {
            // As Java, where an operation that may wait ends in the same way
            // when the channel is closed before it and during it
            throw new AsynchronousCloseException();
        }
        this.ensureOpen();
        if (!this.handle.isBound()) {
            this.bindInternal(new InetSocketAddress(0));
        }
    }

    /**
    @param local the local address, or null for any free port
    @throws AlreadyBoundException if it has one
    @throws ClosedChannelException if the channel is closed
    @throws BindException if the port can not be used
    */
    public bind(local: InetSocketAddress | null): this {
        this.handle.getReceiveLock().lock();
        this.handle.getOperationLock().lock();
        try {
            this.ensureOpen();
            if (this.handle.isBound()) {
                throw new AlreadyBoundException();
            }
            this.bindInternal(local ?? new InetSocketAddress(0));
        } finally {
            this.handle.getOperationLock().unlock();
            this.handle.getReceiveLock().unlock();
        }
        return this;
    }

    /**
    @return the local address, or null if the channel is not bound
    @throws ClosedChannelException if the channel is closed
    */
    public getLocalAddress(): InetSocketAddress | null {
        this.ensureOpen();
        if (!this.handle.isBound()) {
            return null;
        }
        return new InetSocketAddress(this.handle.getLocalAddress(), this.handle.getLocalPort());
    }

    /**
    @throws UnsupportedOperationException if the channel does not have it
    @throws ClosedChannelException if the channel is closed
    */
    public setOption<T>(option: SocketOption<T>, value: T): this {
        if ((option as unknown) !== StandardSocketOptions.SO_BROADCAST) {
            throw new UnsupportedOperationException("'" + option.name() + "' not supported");
        }
        this.handle.getOperationLock().lock();
        try {
            this.ensureOpen();
            const error: number = this.handle.setBroadcast(Boolean(value));
            if (error !== 0) {
                throw DatagramChannel.exceptionOf(error);
            }
        } finally {
            this.handle.getOperationLock().unlock();
        }
        return this;
    }

    /**
    Changes between the blocking mode, where an operation waits until it is
    done, and the one where it does what it can; it waits for the operations
    in progress.
    @throws ClosedChannelException if the channel is closed
    */
    public configureBlocking(block: boolean): this {
        this.handle.getReceiveLock().lock();
        this.handle.getOperationLock().lock();
        try {
            this.ensureOpen();
            this.handle.setBlocking(block);
        } finally {
            this.handle.getOperationLock().unlock();
            this.handle.getReceiveLock().unlock();
        }
        return this;
    }

    public isBlocking(): boolean {
        return this.handle.isBlocking();
    }

    /**
    Receives a datagram into the bytes that remain in the buffer; the ones
    that do not fit are lost. In blocking mode, it waits for one.
    @return the address of the sender, or null if the channel is not blocking
    and there is no datagram
    @throws ClosedChannelException if the channel is closed
    @throws AsynchronousCloseException if it is closed while this waits
    */
    public receive(destination: ByteBuffer): InetSocketAddress | null {
        this.handle.getReceiveLock().lock();
        try {
            this.handle.getOperationLock().lock();
            try {
                this.beginUse();
            } finally {
                this.handle.getOperationLock().unlock();
            }
            return this.takeDatagram(destination);
        } finally {
            this.handle.getReceiveLock().unlock();
        }
    }

    private takeDatagram(destination: ByteBuffer): InetSocketAddress | null {
        this.handle.getLock().lock();
        try {
            while (!this.handle.isClosed() && !this.handle.hasDatagram()) {
                if (!this.handle.isBlocking()) {
                    return null;
                }
                this.handle.getArrived().await();
            }
            if (this.handle.isClosed()) {
                throw new AsynchronousCloseException();
            }
            const room: Uint8Array = destination.array().subarray(destination.position(), destination.limit());
            const datagram = this.handle.takeDatagram(room);
            destination.position(destination.position() + datagram.length);
            return new InetSocketAddress(datagram.address, datagram.port);
        } finally {
            this.handle.getLock().unlock();
        }
    }

    /**
    Sends the bytes that remain in the buffer as a datagram.
    @return how many
    @throws ClosedChannelException if the channel is closed
    @throws AsynchronousCloseException if it is closed, in blocking mode
    @throws SocketException if the datagram can not be sent
    */
    public send(source: ByteBuffer, target: InetSocketAddress): number {
        this.handle.getOperationLock().lock();
        try {
            this.beginUse();
            if (target.getPort() === 0) {
                throw new SocketException("Can't send to port 0");
            }
            const length: number = source.remaining();
            if (length > _DatagramSocketMemory.LAYOUT.MAXIMUM_LENGTH) {
                throw new SocketException("Message too long");
            }
            const data: Uint8Array = source.array().subarray(source.position(), source.limit());
            const error: number = this.handle.send(data, target.getAddress(), target.getPort());
            if (error !== 0) {
                throw DatagramChannel.exceptionOf(error);
            }
            source.position(source.position() + length);
            return length;
        } finally {
            this.handle.getOperationLock().unlock();
        }
    }

    public isOpen(): boolean {
        return !this.handle.isClosed();
    }

    /** @return what another thread needs to use this channel */
    public getSharedMemory(): SharedArrayBuffer {
        return this.handle.getSharedMemory();
    }

    /** Nothing happens when it is closed already */
    public close(): void {
        this.handle.close();
    }
}
