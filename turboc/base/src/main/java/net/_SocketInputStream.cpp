#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

#include "java/net/SocketTimeoutException.h"
#include "java/net/_SocketInputStream.h"
#include "java/net/_SocketWait.h"

/**
`recv`, again after a signal.
@return the number of bytes, not positive at the end or when it is closed
@throws SocketTimeoutException when the time of `Socket::setSoTimeout` ends
*/
long _SocketInputStream::receive(unsigned char* bufferRef, int length)
{
    const int fd = descriptorRef->beginUse();
    if (fd < 0) {
        return -1;
    }
    long n;
    BOOLEAN isTimeout = FALSE;
    do {
        n = 1;
        if (timeout_ > 0) {
            n = _SocketWait::untilReadable(fd, -1, timeout_);
            isTimeout = n == 0;
        }
        if (n > 0) {
            n = ((long)(::recv(fd, ((char*)(bufferRef)), ((size_t)(length)), 0)));
        }
    } while (n < 0 && errno == EINTR);
    descriptorRef->endUse();
    if (isTimeout) {
        throw SocketTimeoutException("Read timed out");
    }
    return n;
}

int _SocketInputStream::read() {
    unsigned char b;
    const long n = receive(&b, 1);
    return (n <= 0) ? -1 : ((int)(b));
}

int _SocketInputStream::read(unsigned char* bufferRef, int offset, int length) {
    const long n = receive(bufferRef + offset, length);
    return (n <= 0) ? -1 : ((int)(n));
}

void _SocketInputStream::close() {
    descriptorRef->close();
}
