#ifndef __DATAGRAM_PACKET__
#define __DATAGRAM_PACKET__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/net/InetAddress.h"
/**
Emulation of `java.net.DatagramPacket`: the data of a datagram that is sent or
received with a `DatagramSocket`, and the host and port at the other end.

As in Java, the packet refers to the buffer it is given: it does not copy nor
own it.

Deviations from Java: the length of the buffer is not known, so only negative
lengths and offsets are rejected, and the methods are not synchronized.
*/
class DatagramPacket {
  private:
    /// BORROW: bytes of the caller; must outlive the use of this packet; never deleted here.
    unsigned char *bufferRef;
    int offset;
    // Length of the data, and the most that a reception may store
    int length;
    int bufferLength;
    InetAddress address;
    // False while the address is null in Java
    BOOLEAN hasAddress;
    int port;

    void init();

  public:
    /**
    A packet to receive datagrams of up to `length` bytes.
    @throws IllegalArgumentException if a length or offset is negative
    */
    /// BORROW: `bufferRef`: bytes of the caller; must outlive the use of this packet; never deleted
    /// here.
    DatagramPacket(unsigned char *bufferRef, int length);
    /// BORROW: `bufferRef`: bytes of the caller; must outlive the use of this packet; never deleted
    /// here.
    DatagramPacket(unsigned char *bufferRef, int offset, int length);

    /**
    A packet to send `length` bytes to a port of a host.
    @throws IllegalArgumentException if a length or offset is negative, or the
    port is not in 0..65535
    */
    /// BORROW: `bufferRef`: bytes of the caller; must outlive the use of this packet; never deleted
    /// here.
    DatagramPacket(unsigned char *bufferRef, int length, const InetAddress &address, int port);
    /// BORROW: `bufferRef`: bytes of the caller; must outlive the use of this packet; never deleted
    /// here.
    DatagramPacket(unsigned char *bufferRef, int offset, int length, const InetAddress &address, int port);

    /**
    @return the host that sent the received datagram, or the destination;
    NULL if there is none.  It belongs to the packet
    */
    /// BORROW (return): address of `address`; never deleted by the caller.
    const InetAddress *getAddress() const { return hasAddress ? &address : (const InetAddress *)NULL; }
    int getPort() const { return port; }
    /// BORROW (return): bytes of the caller that made the packet; never deleted here.
    unsigned char *getData() const { return bufferRef; }
    int getOffset() const { return offset; }
    /// @return the length of the received data, or of the data to send
    int getLength() const { return length; }

    void setAddress(const InetAddress &address);
    void setPort(int port);
    /// BORROW: `bufferRef`: bytes of the caller; must outlive the use of this packet; never deleted
    /// here.
    void setData(unsigned char *bufferRef, int offset, int length);
    void setLength(int length);

    /**
    Internal to `DatagramSocket` (package-private in the JDK): the most that a
    reception may store, and the result of one, that does not change it.
    */
    int _getBufferLength() const { return bufferLength; }
    void _setReceived(int length, const InetAddress &address, int port);
};

#endif
