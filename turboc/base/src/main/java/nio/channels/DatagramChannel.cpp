#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/UnsupportedOperationException.h"
#include "java/net/BindException.h"
#include "java/net/StandardSocketOptions.h"
#include "java/nio/channels/AlreadyBoundException.h"
#include "java/nio/channels/AsynchronousCloseException.h"
#include "java/nio/channels/DatagramChannel.h"

// The type of the lengths of addresses, that the headers without socklen_t
// declare as int
#if (defined(__GLIBC__) && __GLIBC__ >= 2) || defined(__APPLE__)
#define SOCKET_LENGTH socklen_t
#else
#define SOCKET_LENGTH int
#endif

// What sendDatagram gives when the system has no room for the datagram
static const int UNAVAILABLE = -2;

/**
(internal) Holds a lock until the end of its block, also when it ends with
an exception.
*/
class _DatagramChannelLocked {
  private:
    /// BORROW: lock of the channel; valid during the call that makes this object; never deleted
    /// here.
    ReentrantLock &lock;

    _DatagramChannelLocked(const _DatagramChannelLocked &other);
    _DatagramChannelLocked &operator=(const _DatagramChannelLocked &other);

  public:
    explicit _DatagramChannelLocked(ReentrantLock &inLock) : lock(inLock) { lock.lock(); }
    ~_DatagramChannelLocked() { lock.unlock(); }
};

/**
The exception of an error of the system, as `sun.nio.ch.Net` gives it.
*/
static void
throwSocketException(int error)
{
    const String message(strerror(error));
    if ( error == EADDRINUSE || error == EADDRNOTAVAIL || error == EACCES ) {
        throw BindException(message);
    }
    throw SocketException(message);
}

static struct sockaddr_in
toSystemAddress(const InetSocketAddress &address)
{
    struct sockaddr_in result;
    memset(&result, 0, sizeof(result));
    result.sin_family = AF_INET;
    memcpy(&result.sin_addr, address.getAddress().getAddress(), sizeof(result.sin_addr));
    result.sin_port = htons((unsigned short)address.getPort());
    return result;
}

/// OWN (return): new object; the caller deletes it.
static InetSocketAddress *
fromSystemAddress(const struct sockaddr_in &address)
{
    return new InetSocketAddress(
        InetAddress::getByAddress((const unsigned char *)&address.sin_addr, 4),
        ntohs(address.sin_port));
}

DatagramChannel::DatagramChannel()
    : fd(-1), unused(NULL), users(0), closed(FALSE), blocking(TRUE), bound(FALSE)
{
    wakeUpPipe[0] = -1;
    wakeUpPipe[1] = -1;
    // The system never makes the operations wait: waitFor does it
    fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if ( fd < 0 || ::fcntl(fd, F_SETFL, O_NONBLOCK) != 0 || ::pipe(wakeUpPipe) != 0 ) {
        const int error = errno;
        closeDescriptors();
        throwSocketException(error);
    }
    unused = stateLock.newCondition();
}

DatagramChannel::~DatagramChannel()
{
    close();
    delete unused;
}

DatagramChannel *
DatagramChannel::open()
{
    return new DatagramChannel();
}

void
DatagramChannel::closeDescriptors()
{
    const int descriptors[] = {fd, wakeUpPipe[0], wakeUpPipe[1]};
    for ( int i = 0; i < 3; i++ ) {
        if ( descriptors[i] >= 0 ) {
            ::close(descriptors[i]);
        }
    }
    fd = -1;
    wakeUpPipe[0] = -1;
    wakeUpPipe[1] = -1;
}

void
DatagramChannel::ensureOpen() const
{
    if ( closed ) {
        throw ClosedChannelException();
    }
}

void
DatagramChannel::bindInternal(const InetSocketAddress &local)
{
    const struct sockaddr_in address = toSystemAddress(local);
    if ( ::bind(fd, (struct sockaddr *)&address, sizeof(address)) != 0 ) {
        throwSocketException(errno);
    }
    bound = TRUE;
}

/**
Starts an operation with the descriptor, that stays open until endUse.
*/
void
DatagramChannel::beginUse()
{
    _DatagramChannelLocked state(stateLock);
    if ( closed && blocking ) {
        // As Java, where an operation that may wait ends in the same way
        // when the channel is closed before it and during it
        throw AsynchronousCloseException();
    }
    ensureOpen();
    if ( !bound ) {
        bindInternal(InetSocketAddress(0));
    }
    users++;
}

void
DatagramChannel::endUse()
{
    _DatagramChannelLocked state(stateLock);
    users--;
    if ( users == 0 ) {
        unused->signalAll();
    }
}

/**
Waits until the operation that the system refused may be tried again.
@return FALSE when the channel is not blocking, so the operation ends
@throws AsynchronousCloseException if the channel is closed
*/
BOOLEAN
DatagramChannel::waitFor(BOOLEAN toSend)
{
    if ( !isBlocking() ) {
        return FALSE;
    }
    // C++ port note: select instead of poll, which old systems do not have
    const int limit = (fd > wakeUpPipe[0] ? fd : wakeUpPipe[0]) + 1;
    fd_set readable;
    fd_set writable;
    FD_ZERO(&readable);
    FD_ZERO(&writable);
    FD_SET(wakeUpPipe[0], &readable);
    if ( toSend ) {
        FD_SET(fd, &writable);
    }
    else {
        FD_SET(fd, &readable);
    }
    if ( ::select(limit, &readable, &writable, NULL, NULL) < 0 ) {
        if ( errno != EINTR ) {
            throwSocketException(errno);
        }
    }
    else if ( FD_ISSET(wakeUpPipe[0], &readable) ) {
        throw AsynchronousCloseException();
    }
    return TRUE;
}

/**
Receives a datagram, if there is one.
@return the address of the sender, or NULL
*/
InetSocketAddress *
DatagramChannel::receiveDatagram(ByteBuffer &destination)
{
    // A datagram is also received, and lost, when the buffer is full
    unsigned char lost;
    const BOOLEAN full = !destination.hasRemaining();
    /// BORROW: result of `ByteBuffer::array`, `lost`; valid in this function; never deleted here.
    unsigned char *bytesRef = full ? &lost : destination.array() + destination.position();
    const size_t room = full ? sizeof(lost) : (size_t)(destination.remaining());
    struct sockaddr_in source;
    memset(&source, 0, sizeof(source));

    long received;
    do {
        SOCKET_LENGTH length = sizeof(source);
        received = ::recvfrom(fd, bytesRef, room, 0, (struct sockaddr *)&source, &length);
        // A port that nobody listens at is not an error without a connection
    } while ( received < 0 && (errno == EINTR || errno == ECONNREFUSED) );

    if ( received < 0 ) {
        if ( errno != EAGAIN && errno != EWOULDBLOCK ) {
            throwSocketException(errno);
        }
        return NULL;
    }
    if ( !full ) {
        destination.position(destination.position() + (int)received);
    }
    return fromSystemAddress(source);
}

/**
Sends a datagram, if the system has room for it.
@return its length, or UNAVAILABLE
*/
int
DatagramChannel::sendDatagram(ByteBuffer &source, const InetSocketAddress &target)
{
    const struct sockaddr_in destination = toSystemAddress(target);
    const int length = source.remaining();
    long sent;
    do {
        sent = ::sendto(fd, source.array() + source.position(), (size_t)length, 0,
            (struct sockaddr *)&destination, sizeof(destination));
    } while ( sent < 0 && errno == EINTR );

    if ( sent < 0 ) {
        if ( errno == EAGAIN || errno == EWOULDBLOCK ) {
            return UNAVAILABLE;
        }
        if ( errno != ECONNREFUSED ) {
            throwSocketException(errno);
        }
        // The answer to a previous datagram: as in Java, this one is lost
    }
    source.position(source.position() + length);
    return length;
}

DatagramChannel &
DatagramChannel::bind(const InetSocketAddress *localRef)
{
    _DatagramChannelLocked read(readLock);
    _DatagramChannelLocked write(writeLock);
    _DatagramChannelLocked state(stateLock);
    ensureOpen();
    if ( bound ) {
        throw AlreadyBoundException();
    }
    bindInternal(localRef == NULL ? InetSocketAddress(0) : *localRef);
    return *this;
}

InetSocketAddress *
DatagramChannel::getLocalAddress()
{
    _DatagramChannelLocked state(stateLock);
    ensureOpen();
    if ( !bound ) {
        return NULL;
    }
    struct sockaddr_in local;
    SOCKET_LENGTH length = sizeof(local);
    if ( ::getsockname(fd, (struct sockaddr *)&local, &length) != 0 ) {
        throwSocketException(errno);
    }
    return fromSystemAddress(local);
}

DatagramChannel &
DatagramChannel::setOption(const SocketOption<BOOLEAN> &option, BOOLEAN value)
{
    if ( &option != &StandardSocketOptions::SO_BROADCAST_OPTION ) {
        throw UnsupportedOperationException(String("'") + option.name() + "' not supported");
    }
    const int number = value ? 1 : 0;
    _DatagramChannelLocked state(stateLock);
    ensureOpen();
    if ( ::setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &number, sizeof(number)) != 0 ) {
        throwSocketException(errno);
    }
    return *this;
}

InetSocketAddress *
DatagramChannel::receive(ByteBuffer &destination)
{
    _DatagramChannelLocked read(readLock);
    beginUse();
    /// OWN: returned to the caller.
    InetSocketAddress *sender;
    try {
        do {
            sender = receiveDatagram(destination);
        } while ( sender == NULL && waitFor(FALSE) );
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        endUse();
        throw;
    }
#endif
    endUse();
    return sender;
}

int
DatagramChannel::send(ByteBuffer &source, const InetSocketAddress &target)
{
    _DatagramChannelLocked write(writeLock);
    beginUse();
    int sent;
    try {
        if ( target.getPort() == 0 ) {
            throw SocketException("Can't send to port 0");
        }
        do {
            sent = sendDatagram(source, target);
        } while ( sent == UNAVAILABLE && waitFor(TRUE) );
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        endUse();
        throw;
    }
#endif
    endUse();
    return sent == UNAVAILABLE ? 0 : sent;
}

DatagramChannel &
DatagramChannel::configureBlocking(BOOLEAN block)
{
    _DatagramChannelLocked read(readLock);
    _DatagramChannelLocked write(writeLock);
    _DatagramChannelLocked state(stateLock);
    ensureOpen();
    blocking = block;
    return *this;
}

BOOLEAN
DatagramChannel::isBlocking()
{
    _DatagramChannelLocked state(stateLock);
    return blocking;
}

BOOLEAN
DatagramChannel::isOpen()
{
    _DatagramChannelLocked state(stateLock);
    return !closed;
}

void
DatagramChannel::close()
{
    _DatagramChannelLocked state(stateLock);
    if ( closed ) {
        return;
    }
    closed = TRUE;
    // This byte is never read: it wakes up every blocked operation
    while ( ::write(wakeUpPipe[1], "", 1) < 0 && errno == EINTR ) {
    }
    while ( users > 0 ) {
        unused->await();
    }
    closeDescriptors();
}
