#ifndef __INET_SOCKET_ADDRESS__
#define __INET_SOCKET_ADDRESS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/net/InetAddress.h"

/**
Emulation of `java.net.InetSocketAddress`: a port of a host.  As
`InetAddress`, it is immutable and it is used by value.

Deviation from Java: the host is always an IP address (the names are resolved
with `InetAddress::getByName`), so no address is unresolved, and there is no
`SocketAddress`, since it is the only type of address.
*/
class InetSocketAddress {
  private:
    InetAddress address;
    int port;

    void checkPort() const;

  public:
    /**
    A port of the wildcard address, 0.0.0.0.
    @param port 0 for any free one
    @throws IllegalArgumentException if the port is not in 0..65535
    */
    explicit InetSocketAddress(int port);

    /// @throws IllegalArgumentException if the port is not in 0..65535
    InetSocketAddress(const InetAddress &address, int port);

    const InetAddress &getAddress() const { return address; }
    int getPort() const { return port; }

    BOOLEAN equals(const InetSocketAddress &other) const;
};

#endif
