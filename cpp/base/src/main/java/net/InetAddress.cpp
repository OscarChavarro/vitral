#include <cstring>

#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "java/net/InetAddress.h"
#include "java/net/UnknownHostException.h"
namespace java {
namespace net {

namespace {

/**
@return the IPv4 addresses of a host
@throws UnknownHostException if there are none
*/
/// OWN (return): list made by `getaddrinfo`; the caller releases it with `freeaddrinfo`.
addrinfo *findAddresses(const java::String &host)
{
    addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    addrinfo *result = nullptr;
    const int status = ::getaddrinfo(host.c_str(), nullptr, &hints, &result);
    if ( status != 0 ) {
        throw UnknownHostException(host + ": " + gai_strerror(status));
    }
    return result;
}

/// @return the 4 bytes of an address of the list, in network byte order
/// BORROW (return): part of `entryRef`; never deleted by the caller.
const unsigned char *bytesOf(const addrinfo *entryRef)
{
    return reinterpret_cast<const unsigned char *>(
        &reinterpret_cast<const sockaddr_in *>(entryRef->ai_addr)->sin_addr);
}

/// @return true for an address in numbers ("127.0.0.1"), that is not a name
bool isNumeric(const java::String &host)
{
    for ( int i = 0; i < host.length(); i++ ) {
        const char c = host.charAt(i);
        if ( c != '.' && (c < '0' || c > '9') ) {
            return false;
        }
    }
    return true;
}

}

InetAddress::InetAddress(int a, int b, int c, int d)
{
    address[0] = static_cast<unsigned char>(a);
    address[1] = static_cast<unsigned char>(b);
    address[2] = static_cast<unsigned char>(c);
    address[3] = static_cast<unsigned char>(d);
}

InetAddress::InetAddress(const unsigned char *addressRef, const java::String &hostName) : hostName(hostName)
{
    std::memcpy(address, addressRef, sizeof(address));
}

InetAddress InetAddress::getByAddress(const unsigned char *addressRef, int length)
{
    if ( length != 4 ) {
        throw UnknownHostException("addr is of illegal length");
    }
    return InetAddress(addressRef[0], addressRef[1], addressRef[2], addressRef[3]);
}

InetAddress InetAddress::getByName(const java::String &host)
{
    if ( host.isEmpty() ) {
        return getLoopbackAddress();
    }

    /// OWN: list made by `getaddrinfo`; released with `freeaddrinfo` in this function.
    addrinfo *result = findAddresses(host);
    const InetAddress found(bytesOf(result), isNumeric(host) ? java::String() : host);
    ::freeaddrinfo(result);
    return found;
}

InetAddress InetAddress::getLocalHost()
{
    char name[NI_MAXHOST] = "";
    if ( ::gethostname(name, sizeof(name) - 1) != 0 ) {
        return getLoopbackAddress();
    }

    const java::String local(name);
    if ( local.equals("localhost") ) {
        return getLoopbackAddress();
    }
    try {
        /// OWN: list made by `getaddrinfo`; released with `freeaddrinfo` in this function.
        addrinfo *result = findAddresses(local);
        const InetAddress found(bytesOf(result), local);
        ::freeaddrinfo(result);
        return found;
    }
    catch ( const UnknownHostException &e ) {
        throw UnknownHostException(local + ": " + e.getMessage());
    }
}

InetAddress InetAddress::getLoopbackAddress()
{
    const unsigned char loopback[] = {127, 0, 0, 1};
    return InetAddress(loopback, "localhost");
}

java::String InetAddress::getHostName() const
{
    return hostName.isEmpty() ? findHostName() : hostName;
}

java::String InetAddress::findHostName() const
{
    sockaddr_in socketAddress;
    std::memset(&socketAddress, 0, sizeof(socketAddress));
    socketAddress.sin_family = AF_INET;
    std::memcpy(&socketAddress.sin_addr, address, sizeof(address));

    char name[NI_MAXHOST] = "";
    if ( ::getnameinfo(reinterpret_cast<const sockaddr *>(&socketAddress), sizeof(socketAddress),
             name, sizeof(name), nullptr, 0, NI_NAMEREQD) != 0 ) {
        return getHostAddress();
    }

    // As Java: who manages the names of an address may give the name of the
    // host of another one, so the name has to have this address
    try {
        /// OWN: list made by `getaddrinfo`; released with `freeaddrinfo` in this function.
        addrinfo *result = findAddresses(name);
        bool found = false;
        /// BORROW: element of `result`; valid until it is released; never deleted here.
        for ( const addrinfo *entryRef = result; entryRef != nullptr && !found; entryRef = entryRef->ai_next ) {
            found = std::memcmp(bytesOf(entryRef), address, sizeof(address)) == 0;
        }
        ::freeaddrinfo(result);
        return found ? java::String(name) : getHostAddress();
    }
    catch ( const UnknownHostException & ) {
        return getHostAddress();
    }
}

java::String InetAddress::getHostAddress() const
{
    return java::String::format("%d.%d.%d.%d",
        static_cast<int>(address[0]), static_cast<int>(address[1]),
        static_cast<int>(address[2]), static_cast<int>(address[3]));
}

bool InetAddress::isSiteLocalAddress() const
{
    return address[0] == 10 ||
        (address[0] == 172 && (address[1] & 0xF0) == 16) ||
        (address[0] == 192 && address[1] == 168);
}

int InetAddress::hashCode() const
{
    const unsigned int value = (static_cast<unsigned int>(address[0]) << 24) |
        (static_cast<unsigned int>(address[1]) << 16) |
        (static_cast<unsigned int>(address[2]) << 8) | address[3];
    return static_cast<int>(value);
}

} // net
} // java
