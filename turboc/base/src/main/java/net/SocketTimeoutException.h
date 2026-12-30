#ifndef __SOCKET_TIMEOUT_EXCEPTION__
#define __SOCKET_TIMEOUT_EXCEPTION__

#include "java/io/InterruptedIOException.h"

/**
Emulation of `java.net.SocketTimeoutException`: the time given with
`setSoTimeout` ended before a read or an `accept` did. The socket can still
be used.
*/
class SocketTimeoutException : public InterruptedIOException {
  public:
    SocketTimeoutException() : InterruptedIOException() {}
    explicit SocketTimeoutException(const String &message) : InterruptedIOException(message) {}
    virtual ~SocketTimeoutException() {}
};

#endif
