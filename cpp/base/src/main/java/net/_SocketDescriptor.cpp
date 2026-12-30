#include "java/net/_SocketDescriptor.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

namespace java {
namespace net {

_SocketDescriptor::_SocketDescriptor(int fd) : fd(fd), users(0), closed(fd < 0)
{
}

_SocketDescriptor::~_SocketDescriptor()
{
    close();
}

int _SocketDescriptor::beginUse()
{
    lock.lock();
    const int used = closed ? -1 : fd;
    if ( used >= 0 ) {
        users++;
    }
    lock.unlock();
    return used;
}

void _SocketDescriptor::endUse()
{
    lock.lock();
    users--;
    release();
    lock.unlock();
}

int _SocketDescriptor::get() const
{
    lock.lock();
    const int current = closed ? -1 : fd;
    lock.unlock();
    return current;
}

void _SocketDescriptor::close()
{
    lock.lock();
    if ( !closed ) {
        closed = true;
        ::shutdown(fd, SHUT_RDWR);
        release();
    }
    lock.unlock();
}

// With the lock
void _SocketDescriptor::release()
{
    if ( closed && users == 0 && fd >= 0 ) {
        ::close(fd);
        fd = -1;
    }
}

} // net
} // java
