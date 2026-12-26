#include <cerrno>
#include <cstdio>
#include <cstring>

#include "java/net/ServerSocket.h"
#include "java/net/SocketTimeoutException.h"
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
namespace java {
namespace net {

namespace {

const int DEFAULT_BACKLOG = 8;

InetAddress anyLocalAddress()
{
    const unsigned char bytes[4] = {0, 0, 0, 0};
    return InetAddress::getByAddress(bytes, 4);
}

}

ServerSocket::ServerSocket(int port) : listenFd_(-1), port_(port), timeout_(0) {
    bindAndListen(anyLocalAddress(), DEFAULT_BACKLOG);
}

ServerSocket::ServerSocket(int port, int backlog, const InetAddress& bindAddr)
    : listenFd_(-1), port_(port), timeout_(0) {
    bindAndListen(bindAddr, backlog > 0 ? backlog : DEFAULT_BACKLOG);
}

void ServerSocket::bindAndListen(const InetAddress& address, int backlog) {
    listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) { std::perror("ServerSocket: socket"); return; }

    int yes = 1;
    ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    std::memcpy(&addr.sin_addr, address.getAddress(), 4);
    addr.sin_port        = htons(static_cast<uint16_t>(port_));

    if (::bind(listenFd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("ServerSocket: bind");
        ::close(listenFd_); listenFd_ = -1; return;
    }
    // As Java, the port 0 is a free port chosen by the system
    socklen_t length = sizeof(addr);
    if (::getsockname(listenFd_, reinterpret_cast<struct sockaddr*>(&addr), &length) == 0) {
        port_ = ntohs(addr.sin_port);
    }
    if (::listen(listenFd_, backlog) < 0) {
        std::perror("ServerSocket: listen");
        ::close(listenFd_); listenFd_ = -1;
    }
}

namespace {

// The connection of an accepted client
class AcceptedSocket : public Socket {
public:
    explicit AcceptedSocket(int fd) : Socket(fd) {}
};

}

Socket* ServerSocket::accept() {
    if (timeout_ > 0 && listenFd_ >= 0) {
        struct pollfd waiting;
        waiting.fd = listenFd_;
        waiting.events = POLLIN;
        waiting.revents = 0;
        const int ready = ::poll(&waiting, 1, timeout_);
        if (ready == 0) {
            throw SocketTimeoutException("Accept timed out");
        }
        if (ready < 0) {
            return NULL;
        }
    }
    int clientFd = ::accept(listenFd_, NULL, NULL);
    if (clientFd < 0) {
        if (errno != EINTR && errno != EBADF && errno != EINVAL && errno != ECONNABORTED) {
            std::perror("ServerSocket: accept");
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

} // net
} // java
