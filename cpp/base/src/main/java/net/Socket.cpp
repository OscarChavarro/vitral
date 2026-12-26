#include "java/net/Socket.h"
#include <cstdio>
#include <cstring>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
namespace java {
namespace net {

int Socket::connectToHost(const java::String& host, int port)
{
    char portText[32];
    std::snprintf(portText, sizeof(portText), "%d", port);

    addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    /// OWN: list made by `getaddrinfo`; released with `freeaddrinfo` in this function.
    addrinfo* result = 0;
    if ( getaddrinfo(host.c_str(), portText, &hints, &result) != 0 ) {
        return -1;
    }

    int fd = -1;
    /// BORROW: element of the list of `getaddrinfo`; valid in this loop; released with the list.
    for ( addrinfo* rpRef = result; rpRef != 0; rpRef = rpRef->ai_next ) {
        fd = ::socket(rpRef->ai_family, rpRef->ai_socktype, rpRef->ai_protocol);
        if ( fd < 0 ) {
            continue;
        }
        if ( ::connect(fd, rpRef->ai_addr, rpRef->ai_addrlen) == 0 ) {
            break;
        }
        ::close(fd);
        fd = -1;
    }
    freeaddrinfo(result);
    return fd;
}

Socket::Socket(const java::String& host, int port)
    : fd_(connectToHost(host, port)), in_(fd_), out_(fd_)
{
}

void Socket::close() {
    if (fd_ >= 0) {
        ::shutdown(fd_, SHUT_RDWR);
        ::close(fd_);
        fd_ = -1;
    }
}

void Socket::setSoTimeout(int timeout) {
    struct timeval limit;
    limit.tv_sec = timeout / 1000;
    limit.tv_usec = (timeout % 1000) * 1000;
    ::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
}

void Socket::shutdownInput() {
    if (fd_ >= 0) {
        ::shutdown(fd_, SHUT_RD);
    }
}

void Socket::shutdownOutput() {
    if (fd_ >= 0) {
        ::shutdown(fd_, SHUT_WR);
    }
}

} // net
} // java
