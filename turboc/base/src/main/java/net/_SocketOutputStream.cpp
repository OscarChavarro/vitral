#include "java/lang/RuntimeException.h"
#include "java/net/_SocketOutputStream.h"
#include <sys/socket.h>
#include <unistd.h>

void _SocketOutputStream::write(int value) {
    unsigned char b = ((unsigned char)(value & 0xFF));
    if (::send(fd_, &b, 1, 0) <= 0)
        throw RuntimeException("socket write error");
}

void _SocketOutputStream::write(const unsigned char* bufferRef, int offset, int length) {
    /// BORROW: parameter `bufferRef`; valid in this function; never deleted here.
    const unsigned char* pRef = bufferRef + offset;
    int remaining = length;
    while (remaining > 0) {
        ssize_t sent = ::send(fd_, pRef, ((size_t)(remaining)), 0);
        if (sent <= 0)
            throw RuntimeException("socket write error");
        pRef += sent;
        remaining -= ((int)(sent));
    }
}

void _SocketOutputStream::close() {
    ::close(fd_);
}
