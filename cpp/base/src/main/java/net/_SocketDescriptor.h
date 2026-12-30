#ifndef __JAVA_NET_SOCKET_DESCRIPTOR__
#define __JAVA_NET_SOCKET_DESCRIPTOR__

#include "java/util/concurrent/locks/ReentrantLock.h"

namespace java {
namespace net {

/**
The descriptor of the connection that a `Socket` and its streams share
(internal to them), until one of them closes it. The system closes it when the
last operation in progress ends, so its number is not reused in the middle of
one.
*/
class _SocketDescriptor {
  private:
    int fd;
    // Threads that are using the descriptor
    int users;
    bool closed;
    mutable java::ReentrantLock lock;

    _SocketDescriptor(const _SocketDescriptor &other);
    _SocketDescriptor &operator=(const _SocketDescriptor &other);

    void release();

  public:
    /**
    @param fd descriptor of a connection, or -1 for a closed socket
    */
    explicit _SocketDescriptor(int fd);
    ~_SocketDescriptor();

    /**
    @return the descriptor, that stays open until `endUse`, or -1 when it is
    closed, and then `endUse` is not called
    */
    int beginUse();
    void endUse();

    /**
    @return the descriptor, or -1 when it is closed
    */
    int get() const;

    /**
    Ends the connection, and the operations of other threads that wait for it.
    */
    void close();
};

} // net
} // java

#endif
