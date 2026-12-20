#ifndef __STANDARD_SOCKET_OPTIONS__
#define __STANDARD_SOCKET_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/net/SocketOption.h"

/**
Emulation of `java.net.StandardSocketOptions`, the option that
`DatagramChannel` needs.

Deviation from Java: the name ends in `_OPTION`, since `SO_BROADCAST` is a
macro of the system.
*/
class StandardSocketOptions {
  private:
    StandardSocketOptions();

  public:
    /// Datagrams may be sent to a broadcast address
    static const SocketOption<BOOLEAN> SO_BROADCAST_OPTION;
};

#endif
