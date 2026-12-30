#ifndef __SOCKET__
#define __SOCKET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/net/_SocketDescriptor.h"
#include "java/net/_SocketInputStream.h"
#include "java/net/_SocketOutputStream.h"

/**
Emulation of `java.net.Socket`: a TCP connection.
*/
class Socket {
    _SocketDescriptor descriptor_;
    _SocketInputStream  in_;
    _SocketOutputStream out_;

    static int connectToHost(const String& host, int port);

    Socket(const Socket&);
    Socket& operator=(const Socket&);

protected:
    /**
    A socket over a connected file descriptor, as the sockets that
    `ServerSocket.accept` returns (Java builds them from a `SocketImpl`).
    */
    explicit Socket(int fd) : descriptor_(fd), in_(&descriptor_), out_(&descriptor_) {}

public:
    Socket(const String& host, int port);
    virtual ~Socket() { close(); }

    /// BORROW (return): address of `in_`; never deleted by the caller.
    InputStream*  getInputStream()  { return &in_;  }
    /// BORROW (return): address of `out_`; never deleted by the caller.
    OutputStream* getOutputStream() { return &out_; }
    BOOLEAN isConnected() const { return fd() >= 0; }
    BOOLEAN isClosed() const { return fd() < 0; }
    // C++ port note: the descriptor of the connection, for the systems
    // without threads, which watch it in an event loop
    int fd() const { return ((_SocketDescriptor*)&descriptor_)->get(); }

    /**
    Limits the time that a read of the input stream waits: then it throws
    `SocketTimeoutException`, and the socket can still be used.
    @param timeout milliseconds, or 0 to wait without limit
    */
    void setSoTimeout(int timeout) { in_.setSoTimeout(timeout); }

    /**
    As Java: the reads of this side find the end of the stream, also the one
    that another thread is waiting for.
    */
    void shutdownInput();

    /**
    As Java: the other side finds the end of the stream after the bytes
    already written, and this side can not write more.
    */
    void shutdownOutput();
    /**
    Closes the connection, also for its streams and for the threads that wait
    for them; closing a stream closes the socket.
    */
    void close();
};

#endif
