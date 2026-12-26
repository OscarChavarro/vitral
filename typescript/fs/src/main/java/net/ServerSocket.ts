import type { Worker } from "node:worker_threads";

import { CLOSEABLE, type Closeable } from "@vitral/base/java/io/Closeable";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { BindException } from "@vitral/base/java/net/BindException";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";

import { Socket } from "./Socket.js";
import { _SocketHandle } from "./_SocketHandle.js";
import { _SocketMemory } from "./_SocketMemory.js";
import { _SocketWorker } from "./_SocketWorker.js";

/**
Emulation of `java.net.ServerSocket`: binds a port, accepts client
connections. As in Java, `accept` blocks the calling thread.

Deviations from Java: IPv4 only; and only the thread that made it can use it
(another thread can use the accepted sockets, see `Socket.getSharedMemory`).
*/
export class ServerSocket implements Closeable {
    public static readonly [CLOSEABLE] = true;
    private static readonly DEFAULT_BACKLOG = 50;

    private readonly handle: _SocketHandle;
    private readonly worker: Worker;

    /**
    @param port the port, or 0 for a free one chosen by the system
    @param backlog connections that may wait in the system; when it is not
    positive, a default one
    @param bindAddr address of this computer, all of them by default: with
    the loopback address, other computers can not connect
    @throws BindException if the port can not be used
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    public constructor(port: number, backlog = ServerSocket.DEFAULT_BACKLOG, bindAddr: InetAddress | null = null) {
        if (port < 0 || port > 0xffff) {
            throw new IllegalArgumentException("Port value out of range: " + port);
        }
        const memory: _SocketMemory = new _SocketMemory();
        this.handle = new _SocketHandle(memory);
        this.worker = _SocketWorker.start(memory, true);
        const error: number = this.handle.listen(
            bindAddr ?? InetAddress.getByAddress([0, 0, 0, 0]),
            port,
            backlog > 0 ? backlog : ServerSocket.DEFAULT_BACKLOG,
        );
        if (error !== 0) {
            this.close();
            throw new BindException(_SocketHandle.messageOf(error));
        }
    }

    /**
    Limits the time that `accept` waits.
    @param timeout milliseconds, or 0 to wait without limit
    @throws SocketException if the socket is closed
    @throws IllegalArgumentException if the timeout is negative
    */
    public setSoTimeout(timeout: number): void {
        if (this.isClosed()) {
            throw new SocketException("Socket is closed");
        }
        if (timeout < 0) {
            throw new IllegalArgumentException("timeout < 0");
        }
        this.handle.setTimeout(timeout);
    }

    /**
    Blocks until a client connects.
    @throws SocketTimeoutException when the time of `setSoTimeout` ends
    @throws SocketException if the socket is closed
    */
    /// OWN (return): new object; the caller closes it
    public accept(): Socket {
        if (this.isClosed()) {
            throw new SocketException("Socket is closed");
        }
        return new Socket(this.handle.accept(this.worker).getBuffer());
    }

    /** @return the port, also after the socket is closed, as in Java */
    public getLocalPort(): number {
        return this.handle.getLocalPort();
    }

    /** @return true, also after the socket is closed, as in Java */
    public isBound(): boolean {
        return true;
    }

    public isClosed(): boolean {
        return this.handle.isClosed();
    }

    /** The accepted sockets stay open. */
    public close(): void {
        this.handle.close();
    }
}
