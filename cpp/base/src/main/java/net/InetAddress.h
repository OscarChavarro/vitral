#ifndef __INET_ADDRESS__
#define __INET_ADDRESS__

#include "java/lang/String.h"
namespace java {
namespace net {

/**
Emulation of `java.net.InetAddress`: the IP address of a host.  As `String`,
it is immutable and it is used by value.

Deviation from Java: only IPv4 addresses (`java.net.Inet4Address`), and what
the name service answers is not kept: `getLocalHost` asks every time, and
`getHostName` too when the address was not made with a name.
*/
class InetAddress {
  private:
    // In network byte order
    unsigned char address[4];
    // The name that the address was made with; empty if there was none
    java::String hostName;

    InetAddress(int a, int b, int c, int d);
    InetAddress(const unsigned char *addressRef, const java::String &hostName);

    java::String findHostName() const;

  public:
    /**
    @param addressRef the bytes of the address, in network byte order
    @param length 4
    @throws UnknownHostException if the length is another one
    */
    /// BORROW: `addressRef`: valid during the call; never deleted here.
    static InetAddress getByAddress(const unsigned char *addressRef, int length);

    /**
    @param host name of a host, or its address ("127.0.0.1"); as in Java, an
    empty one is the loopback address
    @return its first address
    @throws UnknownHostException if it has no address
    */
    static InetAddress getByName(const java::String &host);

    /**
    @return the address of this machine: the one of its name in the system
    @throws UnknownHostException if that name has no address
    */
    static InetAddress getLocalHost();

    /// @return localhost, 127.0.0.1
    static InetAddress getLoopbackAddress();

    /**
    @return the 4 bytes of the address, in network byte order.  They belong to
    this object (Java gives a copy)
    */
    /// BORROW (return): array `address`; never deleted by the caller.
    const unsigned char *getAddress() const { return address; }

    /**
    @return the name that this address was made with (`getByName`,
    `getLocalHost`, `getLoopbackAddress`).  Without one, the name service is
    asked for it, which may take time; if it does not know, or the name it
    gives does not have this address, the address as text
    */
    java::String getHostName() const;

    /// @return the address as text, "127.0.0.1"
    java::String getHostAddress() const;

    /// @return true for 0.0.0.0
    bool isAnyLocalAddress() const { return hashCode() == 0; }

    /// @return true for 127.x.x.x
    bool isLoopbackAddress() const { return address[0] == 127; }

    /**
    @return true for an address of a private network (RFC 1918): 10.x.x.x,
    172.16.x.x to 172.31.x.x and 192.168.x.x
    */
    bool isSiteLocalAddress() const;

    bool equals(const InetAddress &other) const { return hashCode() == other.hashCode(); }

    /// @return the address as an integer, as `java.net.Inet4Address`
    int hashCode() const;
};

} // net
} // java

#endif
