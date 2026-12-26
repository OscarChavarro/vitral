import { CLOSEABLE, type Closeable } from "@vitral/base/java/io/Closeable";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import type { OutputStream } from "@vitral/base/java/io/OutputStream";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { ConnectException } from "@vitral/base/java/net/ConnectException";
import { InetAddress } from "@vitral/base/java/net/InetAddress";
import { SocketException } from "@vitral/base/java/net/SocketException";

import { _NodeHostNameResolver } from "./_NodeHostNameResolver.js";
import { _SocketHandle } from "./_SocketHandle.js";
import { _SocketInputStream } from "./_SocketInputStream.js";
import { _SocketMemory } from "./_SocketMemory.js";
import { _SocketOutputStream } from "./_SocketOutputStream.js";
import { _SocketWorker } from "./_SocketWorker.js";

_NodeHostNameResolver.install();

/**
Emulation of `java.net.Socket`: a TCP connection. As in Java, its operations
block the calling thread, and `close` ends the ones in progress.

As in Java, it can be used from several threads (for example, one blocked in
a read while another writes). The threads of Node do not share objects: a
worker gives the result of `getSharedMemory` to the constructor to use the
same socket.

Deviations from Java: IPv4 only, and a socket is always connected when it is
created.
*/
export class Socket implements Closeable {
    public static readonly [CLOSEABLE] = true;

    private readonly handle: _SocketHandle;
    private readonly input: _SocketInputStream;
    private readonly output: _SocketOutputStream;

    /**
    Connects with a server.
    @throws UnknownHostException if the host has no address
    @throws ConnectException if there is no connection
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    public constructor(host: string, port: number);
    /** @param sharedMemory the one of a socket of another thread */
    public constructor(sharedMemory: SharedArrayBuffer);
    public constructor(host: string | SharedArrayBuffer, port = 0) {
        if (typeof host === "string") {
            if (port < 0 || port > 0xffff) {
                throw new IllegalArgumentException("port out of range:" + port);
            }
            this.handle = Socket.connectToHost(InetAddress.getByName(host), port);
        } else {
            this.handle = new _SocketHandle(new _SocketMemory(host));
        }
        this.input = new _SocketInputStream(this.handle);
        this.output = new _SocketOutputStream(this.handle);
    }

    private static connectToHost(address: InetAddress, port: number): _SocketHandle {
        const memory: _SocketMemory = new _SocketMemory();
        const handle: _SocketHandle = new _SocketHandle(memory);
        _SocketWorker.start(memory, false);
        const error: number = handle.connect(address, port);
        if (error !== 0) {
            handle.close();
            throw new ConnectException(_SocketHandle.messageOf(error));
        }
        return handle;
    }

    /** @throws SocketException if the socket or this side of it is closed */
    /// BORROW (return): stream of this socket
    public getInputStream(): InputStream {
        this.requireOpen();
        if (this.handle.isInputShutdown()) {
            throw new SocketException("Socket input is shutdown");
        }
        return this.input;
    }

    /** @throws SocketException if the socket or this side of it is closed */
    /// BORROW (return): stream of this socket
    public getOutputStream(): OutputStream {
        this.requireOpen();
        if (this.handle.isOutputShutdown()) {
            throw new SocketException("Socket output is shutdown");
        }
        return this.output;
    }

    /**
    Limits the time that a read of the input stream waits: then it throws
    `SocketTimeoutException`, and the socket can still be used.
    @param timeout milliseconds, or 0 to wait without limit
    @throws SocketException if the socket is closed
    @throws IllegalArgumentException if the timeout is negative
    */
    public setSoTimeout(timeout: number): void {
        this.requireOpen();
        if (timeout < 0) {
            throw new IllegalArgumentException("timeout can't be negative");
        }
        this.handle.setTimeout(timeout);
    }

    /**
    The reads of this side find the end of the stream, also the one that
    another thread is waiting for.
    @throws SocketException if the socket or its input is closed
    */
    public shutdownInput(): void {
        this.requireOpen();
        if (this.handle.isInputShutdown()) {
            throw new SocketException("Socket input is already shutdown");
        }
        this.handle.shutdownInput();
    }

    /**
    The other side finds the end of the stream after the bytes already
    written, and this side can not write more.
    @throws SocketException if the socket or its output is closed
    */
    public shutdownOutput(): void {
        this.requireOpen();
        if (this.handle.isOutputShutdown()) {
            throw new SocketException("Socket output is already shutdown");
        }
        this.handle.shutdownOutput();
    }

    private requireOpen(): void {
        if (this.isClosed()) {
            throw new SocketException("Socket is closed");
        }
    }

    /** @return true, also after the socket is closed, as in Java */
    public isConnected(): boolean {
        return true;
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
