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

_SocketOutputStream::_SocketOutputStream(_SocketDescriptor* descriptorRef) : descriptorRef(descriptorRef) {
#if !defined(MSG_NOSIGNAL) && defined(SO_NOSIGPIPE)
    int yes = 1;
    ::setsockopt(descriptorRef->get(), SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof(yes));
#endif
}

void _SocketOutputStream::write(int value) {
    const unsigned char b = static_cast<uint8_t>(value & 0xFF);
    write(&b, 0, 1);
}

void _SocketOutputStream::write(const unsigned char* bufferRef, int offset, int length) {
    /// BORROW: parameter `bufferRef`; valid in this function; never deleted here.
    const unsigned char* pRef = bufferRef + offset;
    int remaining = length;
    const int fd = descriptorRef->beginUse();
    while (fd >= 0 && remaining > 0) {
        const ssize_t sent = ::send(fd, pRef, static_cast<size_t>(remaining), SEND_FLAGS);
        if (sent <= 0)
            break;
        pRef += sent;
        remaining -= static_cast<int>(sent);
    }
    if (fd >= 0) {
        descriptorRef->endUse();
    }
    if (remaining > 0) {
        throw java::RuntimeException("socket write error");
    }
}

void _SocketOutputStream::close() {
    descriptorRef->close();
}

} // net
} // java
