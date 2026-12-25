#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/net/BindException.h"
#include "java/net/DatagramSocket.h"

// Missing in old C libraries (i.e. libc 5), on systems where the port has no
// threads: nobody else takes the datagram between select and recvfrom
#ifndef MSG_DONTWAIT
#define MSG_DONTWAIT 0
#endif

// The type of the lengths of addresses, that the headers without socklen_t
// declare as int
#if (defined(__GLIBC__) && __GLIBC__ >= 2) || defined(__APPLE__)
#define SOCKET_LENGTH socklen_t
#else
#define SOCKET_LENGTH int
#endif

DatagramSocket::DatagramSocket() : fd(-1), unused(NULL), users(0), closed(FALSE)
{
    open(0);
}

DatagramSocket::DatagramSocket(int port) : fd(-1), unused(NULL), users(0), closed(FALSE)
{
    open(port);
}

DatagramSocket::~DatagramSocket()
{
    close();
    delete unused;
}

void DatagramSocket::open(int port)
{
    wakeUpPipe[0] = -1;
    wakeUpPipe[1] = -1;
    if ( port < 0 || port > 0xFFFF ) {
        throw IllegalArgumentException(String("port out of range:") + String::valueOf(port));
    }

    fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if ( fd < 0 || ::pipe(wakeUpPipe) != 0 ) {
        const String message(strerror(errno));
        closeDescriptors();
        throw SocketException(message);
    }

    // As in Java, broadcast is enabled by default
    const int yes = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes));

    struct sockaddr_in local;
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons((unsigned short)port);
    if ( ::bind(fd, (struct sockaddr *)&local, sizeof(local)) != 0 ) {
        const String message(strerror(errno));
        closeDescriptors();
        throw BindException(message);
    }
    unused = lock.newCondition();
}

void DatagramSocket::closeDescriptors()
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

// The descriptors stay open while there are users
void DatagramSocket::beginUse()
{
    lock.lock();
    const BOOLEAN usable = !closed;
    if ( usable ) {
        users++;
    }
    lock.unlock();
    if ( !usable ) {
        throw SocketException("Socket closed");
    }
}

void DatagramSocket::endUse()
{
    lock.lock();
    users--;
    if ( users == 0 ) {
        unused->signalAll();
    }
    lock.unlock();
}

void DatagramSocket::send(const DatagramPacket &packet)
{
    /// BORROW: result of `DatagramPacket::getAddress`; valid in this function; never deleted here.
    const InetAddress *addressRef = packet.getAddress();
    if ( addressRef == NULL ) {
        throw IllegalArgumentException("Address not set");
    }

    struct sockaddr_in destination;
    memset(&destination, 0, sizeof(destination));
    destination.sin_family = AF_INET;
    memcpy(&destination.sin_addr, addressRef->getAddress(), sizeof(destination.sin_addr));
    destination.sin_port = htons((unsigned short)packet.getPort());

    beginUse();
    long sent;
    do {
        sent = ::sendto(fd, packet.getData() + packet.getOffset(), (size_t)packet.getLength(), 0,
            (struct sockaddr *)&destination, sizeof(destination));
    } while ( sent < 0 && errno == EINTR );
    const int error = sent < 0 ? errno : 0;
    endUse();

    if ( error != 0 ) {
        throw SocketException(strerror(error));
    }
}

void DatagramSocket::receive(DatagramPacket &packet)
{
    beginUse();

    // C++ port note: select instead of poll, which old systems do not have
    fd_set readable;
    const int limit = (fd > wakeUpPipe[0] ? fd : wakeUpPipe[0]) + 1;

    struct sockaddr_in sender;
    long received = -1;
    int error = 0;
    BOOLEAN interrupted = FALSE;
    while ( received < 0 && error == 0 && !interrupted ) {
        FD_ZERO(&readable);
        FD_SET(fd, &readable);
        FD_SET(wakeUpPipe[0], &readable);
        if ( ::select(limit, &readable, NULL, NULL, NULL) < 0 ) {
            error = errno == EINTR ? 0 : errno;
        }
        else if ( FD_ISSET(wakeUpPipe[0], &readable) ) {
            interrupted = TRUE;
        }
        else {
            // Another thread may have taken the datagram: then poll again
            SOCKET_LENGTH senderLength = sizeof(sender);
            received = ::recvfrom(fd, packet.getData() + packet.getOffset(),
                (size_t)packet._getBufferLength(), MSG_DONTWAIT,
                (struct sockaddr *)&sender, &senderLength);
            if ( received < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR ) {
                error = errno;
            }
        }
    }
    endUse();

    if ( interrupted ) {
        throw SocketException("Socket closed");
    }
    if ( error != 0 ) {
        throw SocketException(strerror(error));
    }
    packet._setReceived((int)received,
        InetAddress::getByAddress((const unsigned char *)&sender.sin_addr, 4),
        ntohs(sender.sin_port));
}

int DatagramSocket::getLocalPort()
{
    int port = -1;
    lock.lock();
    if ( !closed ) {
        struct sockaddr_in local;
        SOCKET_LENGTH length = sizeof(local);
        if ( ::getsockname(fd, (struct sockaddr *)&local, &length) == 0 ) {
            port = ntohs(local.sin_port);
        }
    }
    lock.unlock();
    return port;
}

BOOLEAN DatagramSocket::isClosed()
{
    lock.lock();
    const BOOLEAN result = closed;
    lock.unlock();
    return result;
}

void DatagramSocket::close()
{
    lock.lock();
    if ( !closed ) {
        closed = TRUE;
        // This byte is never read: it wakes up every receiver
        while ( ::write(wakeUpPipe[1], "", 1) < 0 && errno == EINTR ) {
        }
        while ( users > 0 ) {
            unused->await();
        }
        closeDescriptors();
    }
    lock.unlock();
}
