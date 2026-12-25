import { CLOSEABLE, type Closeable } from "@vitral/base/java/io/Closeable";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { BindException } from "@vitral/base/java/net/BindException";
import { DatagramPacket } from "@vitral/base/java/net/DatagramPacket";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";

import { _DatagramSocketHandle } from "./_DatagramSocketHandle.js";
import { _DatagramSocketMemory } from "./_DatagramSocketMemory.js";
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

    private readonly handle: _DatagramSocketHandle;

    /**
    @param port local port, 0 (the default) for any free one; or the shared
    memory of a socket of another thread
    @throws BindException if the port can not be used
    @throws SocketException if the socket can not be created
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    public constructor(port: number | SharedArrayBuffer = 0) {
        if (typeof port !== "number") {
            this.handle = new _DatagramSocketHandle(port);
            return;
        }
        if (port < 0 || port > 0xffff) {
            throw new IllegalArgumentException("port out of range:" + port);
        }
        this.handle = new _DatagramSocketHandle();
        this.handle.getOperationLock().lock();
        // As in Java, broadcast is enabled by default
        this.handle.setBroadcast(true);
        const error: number = this.handle.bind(InetAddress.getByAddress([0, 0, 0, 0]), port);
        this.handle.getOperationLock().unlock();
        if (error !== 0) {
            this.close();
            throw new BindException(_DatagramSocketHandle.messageOf(error));
        }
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

        let error = 0;
        this.handle.getOperationLock().lock();
        // Another thread may have closed it
        const usable = !this.isClosed();
        if (usable) {
            const data: Uint8Array = packet.getData().subarray(packet.getOffset(), packet.getOffset() + length);
            error = this.handle.send(data, address, packet.getPort());
        }
        this.handle.getOperationLock().unlock();

        if (!usable) {
            throw new SocketException("Socket closed");
        }
        if (error !== 0) {
            throw new SocketException(_DatagramSocketHandle.messageOf(error));
        }
    }

    /**
    Blocks until a datagram arrives, and stores its data, length and sender in
    the packet. What does not fit in the packet is lost.
    @throws SocketException if the socket is closed, also while it waits
    */
    public receive(packet: DatagramPacket): void {
        this.handle.getLock().lock();
        while (!this.isClosed() && !this.handle.hasDatagram()) {
            this.handle.getArrived().await();
        }
        if (this.isClosed()) {
            this.handle.getLock().unlock();
            throw new SocketException("Socket closed");
        }
        const room: Uint8Array = packet
            .getData()
            .subarray(packet.getOffset(), packet.getOffset() + packet._getBufferLength());
        const datagram = this.handle.takeDatagram(room);
        this.handle.getLock().unlock();

        packet._setReceived(datagram.length, datagram.address, datagram.port);
    }

    /** @return the port of the socket, or -1 if it is closed */
    public getLocalPort(): number {
        return this.isClosed() ? -1 : this.handle.getLocalPort();
    }

    public isClosed(): boolean {
        return this.handle.isClosed();
    }

    /** @return what another thread needs to use this socket */
    public getSharedMemory(): SharedArrayBuffer {
        return this.handle.getSharedMemory();
    }

    public close(): void {
        this.handle.close();
    }
}
