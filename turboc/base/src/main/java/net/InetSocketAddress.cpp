#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/net/InetSocketAddress.h"

static const unsigned char WILDCARD[] = {0, 0, 0, 0};

InetSocketAddress::InetSocketAddress(int port) : address(InetAddress::getByAddress(WILDCARD, 4)), port(port)
{
    checkPort();
}

InetSocketAddress::InetSocketAddress(const InetAddress &address, int port) : address(address), port(port)
{
    checkPort();
}

void InetSocketAddress::checkPort() const
{
    if ( port < 0 || port > 0xFFFF ) {
        throw IllegalArgumentException(String("port out of range:") + String::valueOf(port));
    }
}

BOOLEAN InetSocketAddress::equals(const InetSocketAddress &other) const
{
    return port == other.port && address.equals(other.address);
}
