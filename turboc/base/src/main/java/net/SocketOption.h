#ifndef __SOCKET_OPTION__
#define __SOCKET_OPTION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Emulation of `java.net.SocketOption`: an option of a socket, whose value is of
type T.  As in Java, the standard ones are the constants of
`StandardSocketOptions`, and an option is only equal to itself.
*/
template <class T>
class SocketOption {
  private:
    const char *text;

    SocketOption(const SocketOption &other);
    SocketOption &operator=(const SocketOption &other);

  public:
    explicit SocketOption(const char *name) : text(name) {}

    String name() const { return String(text); }
};

#endif
