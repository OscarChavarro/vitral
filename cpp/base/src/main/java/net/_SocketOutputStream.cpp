#include "java/lang/RuntimeException.h"
#include <cstdint>

#include "java/net/_SocketOutputStream.h"
#include <sys/socket.h>
#include <unistd.h>
namespace java {
namespace net {

namespace {

// As in Java, writing to a connection closed by the other side is an
// exception, not a SIGPIPE that ends the program
#ifdef MSG_NOSIGNAL
const int SEND_FLAGS = MSG_NOSIGNAL;
#else
const int SEND_FLAGS = 0;
#endif

}

_SocketOutputStream::_SocketOutputStream(int fd) : fd_(fd) {
#if !defined(MSG_NOSIGNAL) && defined(SO_NOSIGPIPE)
    int yes = 1;
    ::setsockopt(fd_, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof(yes));
#endif
}

void _SocketOutputStream::write(int value) {
    uint8_t b = static_cast<uint8_t>(value & 0xFF);
    if (::send(fd_, &b, 1, SEND_FLAGS) <= 0)
        throw java::RuntimeException("socket write error");
}

void _SocketOutputStream::write(const unsigned char* bufferRef, int offset, int length) {
    /// BORROW: parameter `bufferRef`; valid in this function; never deleted here.
    const unsigned char* pRef = bufferRef + offset;
    int remaining = length;
    while (remaining > 0) {
        ssize_t sent = ::send(fd_, pRef, static_cast<size_t>(remaining), SEND_FLAGS);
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
