#ifndef __JAVA_SOCKET_OPTION__
#define __JAVA_SOCKET_OPTION__

#include "java/lang/String.h"

namespace java {
namespace net {

/**
Emulation of `java.net.SocketOption`: an option of a socket, whose value is of
type T.  As in Java, the standard ones are the constants of
`StandardSocketOptions`, and an option is only equal to itself.
*/
template <class T>
class SocketOption {
  private:
    /// BORROW: string constant; never deleted.
    const char *textRef;

    SocketOption(const SocketOption &other);
    SocketOption &operator=(const SocketOption &other);

  public:
    /// BORROW: `nameRef`: string constant; never deleted here.
    constexpr explicit SocketOption(const char *nameRef) : textRef(nameRef) {}

    java::String name() const { return textRef; }
};

} // net
} // java

#endif
