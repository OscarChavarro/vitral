#include "java/lang/RuntimeException.h"
#include "java/net/_SocketOutputStream.h"
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

// As in Java, writing to a connection closed by the other side is an
// exception, not a SIGPIPE that ends the program
#if defined(MSG_NOSIGNAL) || defined(SO_NOSIGPIPE)
#ifdef MSG_NOSIGNAL
static const int SEND_FLAGS = MSG_NOSIGNAL;
#else
static const int SEND_FLAGS = 0;
#endif

/// BORROW: `bytesRef`: valid during the call; never deleted here.
static long sendBytes(int fd, const unsigned char* bytesRef, int length)
{
    return ((long)(::send(fd, ((const char*)(bytesRef)), ((size_t)(length)), SEND_FLAGS)));
}
#else
// Legacy systems have no option for it: the signal is ignored meanwhile
/// BORROW: `bytesRef`: valid during the call; never deleted here.
static long sendBytes(int fd, const unsigned char* bytesRef, int length)
{
    void (*previous)(int) = ((void (*)(int))(signal(SIGPIPE, SIG_IGN)));
    const long sent = ((long)(::send(fd, ((const char*)(bytesRef)), ((size_t)(length)), 0)));
    const int error = errno;
    signal(SIGPIPE, previous);
    errno = error;
    return sent;
}
#endif

_SocketOutputStream::_SocketOutputStream(_SocketDescriptor* descriptorRef) : descriptorRef(descriptorRef) {
#if !defined(MSG_NOSIGNAL) && defined(SO_NOSIGPIPE)
    int yes = 1;
    ::setsockopt(descriptorRef->get(), SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof(yes));
#endif
}

void _SocketOutputStream::write(int value) {
    const unsigned char b = ((unsigned char)(value & 0xFF));
    write(&b, 0, 1);
}

void _SocketOutputStream::write(const unsigned char* bufferRef, int offset, int length) {
    /// BORROW: parameter `bufferRef`; valid in this function; never deleted here.
    const unsigned char* pRef = bufferRef + offset;
    int remaining = length;
    const int fd = descriptorRef->beginUse();
    while (fd >= 0 && remaining > 0) {
        const long sent = sendBytes(fd, pRef, remaining);
        if (sent <= 0)
            break;
        pRef += sent;
        remaining -= ((int)(sent));
    }
    if (fd >= 0) {
        descriptorRef->endUse();
    }
    if (remaining > 0) {
        throw RuntimeException("socket write error");
    }
}

void _SocketOutputStream::close() {
    descriptorRef->close();
}
