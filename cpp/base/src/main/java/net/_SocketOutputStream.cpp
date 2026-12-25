#include "java/lang/RuntimeException.h"
#include <cstdint>

#include "java/net/_SocketOutputStream.h"
#include <sys/socket.h>
#include <unistd.h>
namespace java {
namespace net {

void _SocketOutputStream::write(int value) {
    uint8_t b = static_cast<uint8_t>(value & 0xFF);
    if (::send(fd_, &b, 1, 0) <= 0)
        throw java::RuntimeException("socket write error");
}

void _SocketOutputStream::write(const unsigned char* bufferRef, int offset, int length) {
    /// BORROW: parameter `bufferRef`; valid in this function; never deleted here.
    const unsigned char* pRef = bufferRef + offset;
    int remaining = length;
    while (remaining > 0) {
        ssize_t sent = ::send(fd_, pRef, static_cast<size_t>(remaining), 0);
        if (sent <= 0)
            throw java::RuntimeException("socket write error");
        pRef += sent;
        remaining -= static_cast<int>(sent);
    }
}

void _SocketOutputStream::close() {
    ::close(fd_);
}

} // net
} // java
