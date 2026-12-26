#include <cerrno>
#include <cstdint>

#include "java/net/SocketTimeoutException.h"
#include "java/net/_SocketInputStream.h"
#include <sys/socket.h>
#include <unistd.h>
namespace java {
namespace net {

namespace {

/**
`recv`, again after a signal (with a time limit the system does not do it).
@throws SocketTimeoutException when the time of `Socket::setSoTimeout` ends
*/
/// BORROW: `bufferRef`: valid during the call; never deleted here.
ssize_t receive(int fd, unsigned char* bufferRef, size_t length)
{
    ssize_t n;
    do {
        n = ::recv(fd, bufferRef, length, 0);
    } while (n < 0 && errno == EINTR);
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        throw SocketTimeoutException("Read timed out");
    }
    return n;
}

}

int _SocketInputStream::read() {
    uint8_t b;
    ssize_t n = receive(fd_, &b, 1);
    return (n <= 0) ? -1 : static_cast<int>(b);
}

int _SocketInputStream::read(unsigned char* bufferRef, int offset, int length) {
    ssize_t n = receive(fd_, bufferRef + offset, static_cast<size_t>(length));
    return (n <= 0) ? -1 : static_cast<int>(n);
}

void _SocketInputStream::close() {
    ::close(fd_);
}

} // net
} // java
