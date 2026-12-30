#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "java/net/ServerSocket.h"
#include "java/net/SocketTimeoutException.h"
#include "java/net/_SocketWait.h"
#include <sys/socket.h>
#include <fcntl.h>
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

static const int DEFAULT_BACKLOG = 8;

static InetAddress anyLocalAddress()
{
    const unsigned char bytes[4] = {0, 0, 0, 0};
    return InetAddress::getByAddress(bytes, 4);
}

ServerSocket::ServerSocket(int port) : listenFd_(-1), port_(port), timeout_(0),
      unused_(NULL), users_(0), closed_(FALSE) {
    bindAndListen(anyLocalAddress(), DEFAULT_BACKLOG);
}

ServerSocket::ServerSocket(int port, int backlog, const InetAddress& bindAddr)
    : listenFd_(-1), port_(port), timeout_(0),
      unused_(NULL), users_(0), closed_(FALSE) {
    bindAndListen(bindAddr, backlog > 0 ? backlog : DEFAULT_BACKLOG);
}

void ServerSocket::bindAndListen(const InetAddress& address, int backlog) {
    unused_ = lock_.newCondition();
    wakeUpPipe_[0] = -1;
    wakeUpPipe_[1] = -1;
    listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) { perror("ServerSocket: socket"); return; }

    int yes = 1;
    ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    memcpy(&addr.sin_addr, address.getAddress(), 4);
    addr.sin_port        = htons(((unsigned short)(port_)));

    if (::bind(listenFd_, ((struct sockaddr*)(&addr)), sizeof(addr)) < 0) {
        perror("ServerSocket: bind");
        closeDescriptors(); return;
    }
    // As Java, the port 0 is a free port chosen by the system
    SOCKET_LENGTH length = sizeof(addr);
    if (::getsockname(listenFd_, ((struct sockaddr*)(&addr)), &length) == 0) {
        port_ = ntohs(addr.sin_port);
    }
    if (::listen(listenFd_, backlog) < 0) {
        perror("ServerSocket: listen");
        closeDescriptors(); return;
    }

    // The wait is the one of `accept`, which also looks at the pipe: another
    // thread may take the connection before it
    const int flags = ::fcntl(listenFd_, F_GETFL, 0);
    if (::pipe(wakeUpPipe_) != 0 || ::fcntl(listenFd_, F_SETFL, flags | O_NONBLOCK) != 0) {
        perror("ServerSocket: pipe");
        closeDescriptors();
    }
}

ServerSocket::~ServerSocket() {
    close();
    delete unused_;
}

void ServerSocket::closeDescriptors() {
    const int descriptors[] = {listenFd_, wakeUpPipe_[0], wakeUpPipe_[1]};
    for (int i = 0; i < 3; i++) {
        if (descriptors[i] >= 0) {
            ::close(descriptors[i]);
        }
    }
    listenFd_ = -1;
    wakeUpPipe_[0] = -1;
    wakeUpPipe_[1] = -1;
}

// The connection of an accepted client
class AcceptedSocket : public Socket {
public:
    explicit AcceptedSocket(int fd) : Socket(fd) {}
};

Socket* ServerSocket::accept() {
    lock_.lock();
    const BOOLEAN isUsable = !closed_ && listenFd_ >= 0;
    if (isUsable) {
        users_++;
    }
    lock_.unlock();
    if (!isUsable) {
        return NULL;
    }

    int clientFd = -1;
    int error = 0;
    BOOLEAN isTimeout = FALSE;
    BOOLEAN isWaiting = TRUE;
    while (isWaiting) {
        const int ready = _SocketWait::untilReadable(listenFd_, wakeUpPipe_[0], timeout_ > 0 ? timeout_ : -1);
        const BOOLEAN isWokenUp = ready == _SocketWait::WOKEN_UP;
        isWaiting = FALSE;
        if (ready < 0) {
            error = errno;
        }
        else if (ready == 0) {
            isTimeout = TRUE;
        }
        else if (!isWokenUp) {
            clientFd = ::accept(listenFd_, NULL, NULL);
            error = clientFd < 0 ? errno : 0;
            // Another thread may have taken the connection: then wait again
            isWaiting = error == EAGAIN || error == EWOULDBLOCK;
        }
    }

    lock_.lock();
    users_--;
    if (users_ == 0) {
        unused_->signalAll();
    }
    lock_.unlock();

    if (isTimeout) {
        throw SocketTimeoutException("Accept timed out");
    }
    if (clientFd < 0) {
        if (error != 0 && error != EINTR && error != ECONNABORTED) {
            errno = error;
            perror("ServerSocket: accept");
        }
        return NULL;
    }
    // Some systems give the client the mode of the server
    ::fcntl(clientFd, F_SETFL, ::fcntl(clientFd, F_GETFL, 0) & ~O_NONBLOCK);
    return new AcceptedSocket(clientFd);
}

BOOLEAN ServerSocket::isBound() const {
    /// BORROW: `lock_`; valid in this function; never deleted here.
    ReentrantLock *lockRef = (ReentrantLock *)&lock_;
    lockRef->lock();
    const BOOLEAN isOpen = !closed_ && listenFd_ >= 0;
    lockRef->unlock();
    return isOpen;
}

void ServerSocket::close() {
    lock_.lock();
    if (!closed_) {
        closed_ = TRUE;
        if (listenFd_ >= 0) {
            // This byte is never read: it wakes up every thread
            while (::write(wakeUpPipe_[1], "", 1) < 0 && errno == EINTR) {
            }
            while (users_ > 0) {
                unused_->await();
            }
            closeDescriptors();
        }
    }
    lock_.unlock();
}
