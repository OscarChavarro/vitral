#ifndef __SERVER_SOCKET__
#define __SERVER_SOCKET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/net/InetAddress.h"
#include "java/net/Socket.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

// Mirrors java.net.ServerSocket: binds a port, accepts client connections.
class ServerSocket {
    int listenFd_;
    int port_;
    // Milliseconds that `accept` waits, or 0 without limit
    int timeout_;
    // Written by close, to end the `accept` in progress
    int wakeUpPipe_[2];
    ReentrantLock lock_;
    /// OWN: deleted in `ServerSocket::~ServerSocket`.
    Condition* unused_;
    // Threads that are inside of `accept`
    int users_;
    BOOLEAN closed_;

    void bindAndListen(const InetAddress& address, int backlog);
    void closeDescriptors();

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
    ~ServerSocket();

    /**
    Limits the time that `accept` waits, as Java `setSoTimeout`.
    @param timeout milliseconds, or 0 to wait without limit
    */
    void setSoTimeout(int timeout) { timeout_ = timeout; }

    // Blocks until a client connects. Caller owns the returned Socket*.
    // Null when the socket is closed, also meanwhile, or the client is gone.
    // Throws SocketTimeoutException when the time of `setSoTimeout` ends.
    /// OWN (return): new object; the caller deletes it.
    Socket* accept();
    /**
    The threads that wait in `accept` get null; this method ends after them.
    */
    void close();
    /**
    @return true when the socket is closed, or when it could not be bound
    (Java throws an `IOException` from the constructor)
    */
    BOOLEAN isClosed() const { return !isBound(); }
    BOOLEAN isBound() const;
    /**
    @return the port given to the constructor, or -1 if it is not bound
    */
    int getLocalPort() const { return isBound() ? port_ : -1; }
    // C++ port note: the listening descriptor (as Socket::fd), for the
    // systems without threads, which watch it in an event loop
    int fd() const { return listenFd_; }
};


#endif
