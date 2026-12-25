#ifndef __SERVER_SOCKET__
#define __SERVER_SOCKET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/net/Socket.h"

// Mirrors java.net.ServerSocket: binds a port, accepts client connections.
class ServerSocket {
    int listenFd_;
    int port_;

    ServerSocket(const ServerSocket&);
    ServerSocket& operator=(const ServerSocket&);
public:
    explicit ServerSocket(int port);
    ~ServerSocket() { close(); }

    // Blocks until a client connects. Caller owns the returned Socket*.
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
