#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

#include "java/net/SocketTimeoutException.h"
#include "java/net/_SocketInputStream.h"
#include "java/net/_SocketWait.h"

/**
`recv`, again after a signal.
@throws SocketTimeoutException when the time of `Socket::setSoTimeout` ends
*/
long _SocketInputStream::receive(unsigned char* bufferRef, int length)
{
    long n;
    do {
        n = 1;
        if (timeout_ > 0) {
            n = _SocketWait::untilReadable(fd_, timeout_);
            if (n == 0) {
                throw SocketTimeoutException("Read timed out");
            }
        }
        if (n > 0) {
            n = ((long)(::recv(fd_, ((char*)(bufferRef)), ((size_t)(length)), 0)));
        }
    } while (n < 0 && errno == EINTR);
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
    ::close(fd_);
}
