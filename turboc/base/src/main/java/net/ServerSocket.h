#ifndef __SERVER_SOCKET__
#define __SERVER_SOCKET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/net/InetAddress.h"
#include "java/net/Socket.h"

// Mirrors java.net.ServerSocket: binds a port, accepts client connections.
class ServerSocket {
    int listenFd_;
    int port_;
    // Milliseconds that `accept` waits, or 0 without limit
    int timeout_;

    void bindAndListen(const InetAddress& address, int backlog);

    ServerSocket(const ServerSocket&);
    ServerSocket& operator=(const ServerSocket&);
public:
    /**
    A server on all the addresses of this computer.
    @param port the port, or 0 for a free one chosen by the system
    */
    explicit ServerSocket(int port);

    /**
    A server on one address only: with the loopback address, other computers
    can not connect.
    @param port the port, or 0 for a free one chosen by the system
    @param backlog connections that may wait for `accept`; when it is not
    positive, a default one
    @param bindAddr address of this computer
    */
    ServerSocket(int port, int backlog, const InetAddress& bindAddr);
    ~ServerSocket() { close(); }

    /**
    Limits the time that `accept` waits, as Java `setSoTimeout`.
    @param timeout milliseconds, or 0 to wait without limit
    */
    void setSoTimeout(int timeout) { timeout_ = timeout; }

    // Blocks until a client connects. Caller owns the returned Socket*.
    // Throws SocketTimeoutException when the time of `setSoTimeout` ends.
    /// OWN (return): new object; the caller deletes it.
    Socket* accept();
    void close();
    /**
    @return true when the socket is closed, or when it could not be bound
    (Java throws an `IOException` from the constructor)
    */
    BOOLEAN isClosed() const { return listenFd_ < 0; }
    BOOLEAN isBound() const { return listenFd_ >= 0; }
    /**
    @return the port given to the constructor, or -1 if it is not bound
    */
    int getLocalPort() const { return listenFd_ >= 0 ? port_ : -1; }
    // C++ port note: the listening descriptor (as Socket::fd), for the
    // systems without threads, which watch it in an event loop
    int fd() const { return listenFd_; }
};


#endif
