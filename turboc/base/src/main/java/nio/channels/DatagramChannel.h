#ifndef __DATAGRAM_CHANNEL__
#define __DATAGRAM_CHANNEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/Closeable.h"
#include "java/net/InetSocketAddress.h"
#include "java/net/SocketOption.h"
#include "java/nio/ByteBuffer.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

/**
Emulation of `java.nio.channels.DatagramChannel`, the part that sends and
receives UDP datagrams without a connection.  As in Java, it is made in
blocking mode, without a local address (the first operation binds it to any
free port) and without permission to send to a broadcast address
(`StandardSocketOptions`); it can be used from several threads (one that
receives and another that sends do not wait for each other), and `close` ends
the operations that are blocked in others.

Deviation from Java: IPv4 only, so `open()` is
`open(StandardProtocolFamily.INET)`.
*/
class DatagramChannel : public Closeable {
  private:
    int fd;
    // Written by close, to end the operations that are blocked
    int wakeUpPipe[2];
    // Held by the operations that receive, and by the ones that send.  Who
    // needs both and the state takes them in this order
    ReentrantLock readLock;
    ReentrantLock writeLock;
    // Guards what follows
    ReentrantLock stateLock;
    /// OWN: deleted in `DatagramChannel::~DatagramChannel`.
    Condition *unused;
    // Threads that are inside of an operation with the descriptor
    int users;
    BOOLEAN closed;
    BOOLEAN blocking;
    BOOLEAN bound;

    DatagramChannel();
    DatagramChannel(const DatagramChannel &other);
    DatagramChannel &operator=(const DatagramChannel &other);

    void ensureOpen() const;
    void closeDescriptors();
    void bindInternal(const InetSocketAddress &local);
    void beginUse();
    void endUse();
    BOOLEAN waitFor(BOOLEAN toSend);
    /// OWN (return): new object; the caller deletes it.
    InetSocketAddress *receiveDatagram(ByteBuffer &destination);
    int sendDatagram(ByteBuffer &source, const InetSocketAddress &target);

  public:
    /**
    A new channel, that the caller owns.
    @throws SocketException if the socket can not be created
    */
    /// OWN (return): new object; the caller deletes it.
    static DatagramChannel *open();

    virtual ~DatagramChannel();

    /**
    @param localRef the local address, or NULL for any free port
    @throws AlreadyBoundException if it has one
    @throws ClosedChannelException if the channel is closed
    @throws BindException if the port can not be used
    */
    /// BORROW: `localRef`: valid during the call; never deleted here.
    DatagramChannel &bind(const InetSocketAddress *localRef);

    /**
    @return the local address, that the caller owns, or NULL if the channel
    is not bound
    @throws ClosedChannelException if the channel is closed
    */
    /// OWN (return): new object; the caller deletes it.
    InetSocketAddress *getLocalAddress();

    /**
    @throws UnsupportedOperationException if the channel does not have it
    @throws ClosedChannelException if the channel is closed
    */
    DatagramChannel &setOption(const SocketOption<BOOLEAN> &option, BOOLEAN value);

    /**
    Changes between the blocking mode, where an operation waits until it is
    done, and the one where it does what it can; it waits for the operations
    in progress.
    @throws ClosedChannelException if the channel is closed
    */
    DatagramChannel &configureBlocking(BOOLEAN block);
    BOOLEAN isBlocking();

    /**
    Receives a datagram into the bytes that remain in the buffer; the ones
    that do not fit are lost.  In blocking mode, it waits for one.
    @return the address of the sender, that the caller owns, or NULL if the
    channel is not blocking and there is no datagram
    @throws ClosedChannelException if the channel is closed
    @throws AsynchronousCloseException if it is closed while this waits
    */
    /// OWN (return): new object; the caller deletes it.
    InetSocketAddress *receive(ByteBuffer &destination);

    /**
    Sends the bytes that remain in the buffer as a datagram.
    @return how many, or 0 if the channel is not blocking and the system has
    no room for them
    @throws ClosedChannelException if the channel is closed
    @throws AsynchronousCloseException if it is closed while this waits
    @throws SocketException if the datagram can not be sent
    */
    int send(ByteBuffer &source, const InetSocketAddress &target);

    BOOLEAN isOpen();

    /// Nothing happens when it is closed already
    virtual void close();
};

#endif
