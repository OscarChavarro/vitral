#include <stdio.h>
#include <string.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "java/net/InetAddress.h"
#include "java/net/UnknownHostException.h"

InetAddress::InetAddress(int a, int b, int c, int d)
{
    address[0] = (unsigned char)a;
    address[1] = (unsigned char)b;
    address[2] = (unsigned char)c;
    address[3] = (unsigned char)d;
}

InetAddress InetAddress::getByAddress(const unsigned char *address, int length)
{
    if ( length != 4 ) {
        throw UnknownHostException("addr is of illegal length");
    }
    return InetAddress(address[0], address[1], address[2], address[3]);
}

InetAddress InetAddress::getByName(const String &host)
{
    if ( host.isEmpty() ) {
        return getLoopbackAddress();
    }

    // C++ port note: gethostbyname instead of getaddrinfo, as in Socket
    struct hostent *hostEntry = gethostbyname(host.c_str());
    if ( hostEntry == NULL || hostEntry->h_addrtype != AF_INET || hostEntry->h_addr_list[0] == NULL ) {
        throw UnknownHostException(host + ": Name or service not known");
    }
    unsigned char found[4];
    memcpy(found, hostEntry->h_addr_list[0], sizeof(found));
    return getByAddress(found, 4);
}

InetAddress InetAddress::getLoopbackAddress()
{
    return InetAddress(127, 0, 0, 1);
}

String InetAddress::getHostAddress() const
{
    char text[16];
    sprintf(text, "%d.%d.%d.%d", (int)address[0], (int)address[1],
        (int)address[2], (int)address[3]);
    return String(text);
}

int InetAddress::hashCode() const
{
    const unsigned int value = ((unsigned int)address[0] << 24) |
        ((unsigned int)address[1] << 16) |
        ((unsigned int)address[2] << 8) | address[3];
    return (int)value;
}
