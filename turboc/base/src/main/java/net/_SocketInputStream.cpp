#include "java/net/_SocketInputStream.h"
#include <sys/socket.h>
#include <unistd.h>

int _SocketInputStream::read() {
    unsigned char b;
    ssize_t n = ::recv(fd_, &b, 1, 0);
    return (n <= 0) ? -1 : ((int)(b));
}

int _SocketInputStream::read(unsigned char* bufferRef, int offset, int length) {
    ssize_t n = ::recv(fd_, bufferRef + offset, ((size_t)(length)), 0);
    return (n <= 0) ? -1 : ((int)(n));
}

void _SocketInputStream::close() {
    ::close(fd_);
}
