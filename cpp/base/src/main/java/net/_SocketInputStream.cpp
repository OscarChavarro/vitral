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
@return the number of bytes, not positive at the end or when it is closed
@throws SocketTimeoutException when the time of `Socket::setSoTimeout` ends
*/
/// BORROW: `descriptorRef`, `bufferRef`: valid during the call; never deleted here.
ssize_t receive(_SocketDescriptor* descriptorRef, unsigned char* bufferRef, size_t length)
{
    const int fd = descriptorRef->beginUse();
    if (fd < 0) {
        return -1;
    }
    ssize_t n;
    do {
        n = ::recv(fd, bufferRef, length, 0);
    } while (n < 0 && errno == EINTR);
    const bool isTimeout = n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK);
    descriptorRef->endUse();
    if (isTimeout) {
        throw SocketTimeoutException("Read timed out");
    }
    return n;
}

}

int _SocketInputStream::read() {
    uint8_t b;
    ssize_t n = receive(descriptorRef, &b, 1);
    return (n <= 0) ? -1 : static_cast<int>(b);
}

int _SocketInputStream::read(unsigned char* bufferRef, int offset, int length) {
    ssize_t n = receive(descriptorRef, bufferRef + offset, static_cast<size_t>(length));
    return (n <= 0) ? -1 : static_cast<int>(n);
}

void _SocketInputStream::close() {
    descriptorRef->close();
}

} // net
} // java
