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

InetAddress InetAddress::getByAddress(const unsigned char *addressRef, int length)
{
    if ( length != 4 ) {
        throw UnknownHostException("addr is of illegal length");
    }
    return InetAddress(addressRef[0], addressRef[1], addressRef[2], addressRef[3]);
}

/**
Reads an IPv4 literal of four decimal parts ("a.b.c.d", each 0 to 255).
@return TRUE when `textRef` is one, with its bytes in `outRef`
*/
/// BORROW: `textRef`, `outRef`: valid during the call; never deleted here.
static BOOLEAN parseDottedQuad(const char *textRef, unsigned char outRef[4])
{
    int part = 0;
    int value = -1;
    /// BORROW: parameter `textRef`; valid in this function; never deleted here.
    for ( const char *cRef = textRef; ; cRef++ ) {
        if ( *cRef >= '0' && *cRef <= '9' ) {
            value = (value < 0 ? 0 : value * 10) + (*cRef - '0');
            if ( value > 255 ) {
                return FALSE;
            }
        }
        else if ( *cRef == '.' || *cRef == '\0' ) {
            if ( value < 0 || part > 3 ) {
                return FALSE;
            }
            outRef[part] = (unsigned char)value;
            part++;
            value = -1;
            if ( *cRef == '\0' ) {
                return part == 4;
            }
        }
        else {
            return FALSE;
        }
    }
}

InetAddress InetAddress::getByName(const String &host)
{
    if ( host.isEmpty() ) {
        return getLoopbackAddress();
    }

    // A literal address is not looked up, as in Java: besides, the
    // gethostbyname of libc5 rejects 255.255.255.255 (INADDR_NONE)
    unsigned char literal[4];
    if ( parseDottedQuad(host.c_str(), literal) ) {
        return getByAddress(literal, 4);
    }

    // C++ port note: gethostbyname instead of getaddrinfo, as in Socket
    /// BORROW: result of `gethostbyname`; valid in this function; never deleted here.
    struct hostent *hostEntryRef = gethostbyname(host.c_str());
    if ( hostEntryRef == NULL || hostEntryRef->h_addrtype != AF_INET || hostEntryRef->h_addr_list[0] == NULL ) {
        throw UnknownHostException(host + ": Name or service not known");
    }
    unsigned char found[4];
    memcpy(found, hostEntryRef->h_addr_list[0], sizeof(found));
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

BOOLEAN InetAddress::isSiteLocalAddress() const
{
    return address[0] == 10 ||
        (address[0] == 172 && (address[1] & 0xF0) == 16) ||
        (address[0] == 192 && address[1] == 168);
}
