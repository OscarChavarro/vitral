#ifndef __JAVA_CONNECT_EXCEPTION__
#define __JAVA_CONNECT_EXCEPTION__

#include "java/net/SocketException.h"

namespace java {
namespace net {

/**
Emulation of `java.net.ConnectException`: a connection with an address and
port was not possible, for example because no server is there.
*/
class ConnectException : public SocketException {
  public:
    ConnectException() : SocketException() {}
    explicit ConnectException(const java::String &message) : SocketException(message) {}
    virtual ~ConnectException() {}
};

} // net
} // java

#endif
