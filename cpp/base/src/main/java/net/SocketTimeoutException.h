#ifndef __JAVA_SOCKET_TIMEOUT_EXCEPTION__
#define __JAVA_SOCKET_TIMEOUT_EXCEPTION__

#include "java/io/IOException.h"

namespace java {
namespace net {

/**
Emulation of `java.net.SocketTimeoutException`: the time given with
`setSoTimeout` ended before a read or an `accept` did. The socket can still
be used.
*/
class SocketTimeoutException : public java::IOException {
  public:
    SocketTimeoutException() : java::IOException() {}
    explicit SocketTimeoutException(const java::String &message) : java::IOException(message) {}
    virtual ~SocketTimeoutException() {}
};

} // net
} // java

#endif
