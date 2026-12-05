#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "java/net/ServerSocket.h"
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// The type of the lengths of addresses, that the headers without socklen_t
// declare as int
#if (defined(__GLIBC__) && __GLIBC__ >= 2) || defined(__APPLE__)
#define SOCKET_LENGTH socklen_t
#else
#define SOCKET_LENGTH int
#endif

ServerSocket::ServerSocket(int port) : listenFd_(-1), port_(port) {
    listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) { perror("ServerSocket: socket"); return; }

    int yes = 1;
    ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons(((unsigned short)(port)));

    if (::bind(listenFd_, ((struct sockaddr*)(&addr)), sizeof(addr)) < 0) {
        perror("ServerSocket: bind");
        ::close(listenFd_); listenFd_ = -1; return;
    }
    // As Java, the port 0 is a free port chosen by the system
    SOCKET_LENGTH length = sizeof(addr);
    if (::getsockname(listenFd_, ((struct sockaddr*)(&addr)), &length) == 0) {
        port_ = ntohs(addr.sin_port);
    }
    if (::listen(listenFd_, 8) < 0) {
        perror("ServerSocket: listen");
        ::close(listenFd_); listenFd_ = -1;
    }
}

// The connection of an accepted client
class AcceptedSocket : public Socket {
public:
    explicit AcceptedSocket(int fd) : Socket(fd) {}
};

Socket* ServerSocket::accept() {
    int clientFd = ::accept(listenFd_, NULL, NULL);
    if (clientFd < 0) {
        if (errno != EINTR && errno != EBADF && errno != EINVAL && errno != ECONNABORTED) {
            perror("ServerSocket: accept");
        }
        return NULL;
    }
    return new AcceptedSocket(clientFd);
}

void ServerSocket::close() {
    if (listenFd_ >= 0) {
        ::close(listenFd_);
        listenFd_ = -1;
    }
}
