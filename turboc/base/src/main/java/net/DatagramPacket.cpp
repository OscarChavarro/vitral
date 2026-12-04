#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/net/DatagramPacket.h"

// C++ port note: the state the cpp constructors get from one that delegates,
// which C++98 does not have
void DatagramPacket::init()
{
    buffer = NULL;
    offset = 0;
    length = 0;
    bufferLength = 0;
    hasAddress = FALSE;
    port = 0;
}

DatagramPacket::DatagramPacket(unsigned char *buffer, int length)
    : address(InetAddress::getLoopbackAddress())
{
    init();
    setData(buffer, 0, length);
}

DatagramPacket::DatagramPacket(unsigned char *buffer, int offset, int length)
    : address(InetAddress::getLoopbackAddress())
{
    init();
    setData(buffer, offset, length);
}

DatagramPacket::DatagramPacket(unsigned char *buffer, int length, const InetAddress &address, int port)
    : address(InetAddress::getLoopbackAddress())
{
    init();
    setData(buffer, 0, length);
    setAddress(address);
    setPort(port);
}

DatagramPacket::DatagramPacket(unsigned char *buffer, int offset, int length, const InetAddress &address, int port)
    : address(InetAddress::getLoopbackAddress())
{
    init();
    setData(buffer, offset, length);
    setAddress(address);
    setPort(port);
}

void DatagramPacket::setAddress(const InetAddress &address)
{
    this->address = address;
    hasAddress = TRUE;
}

void DatagramPacket::setPort(int port)
{
    if ( port < 0 || port > 0xFFFF ) {
        throw IllegalArgumentException(String("Port out of range:") + String::valueOf(port));
    }
    this->port = port;
}

void DatagramPacket::setData(unsigned char *buffer, int offset, int length)
{
    if ( offset < 0 || length < 0 || (buffer == NULL && length > 0) ) {
        throw IllegalArgumentException("illegal length or offset");
    }
    this->buffer = buffer;
    this->offset = offset;
    this->length = length;
    bufferLength = length;
}

void DatagramPacket::setLength(int length)
{
    if ( length < 0 ) {
        throw IllegalArgumentException("illegal length");
    }
    this->length = length;
    bufferLength = length;
}

void DatagramPacket::_setReceived(int length, const InetAddress &address, int port)
{
    this->length = length;
    this->address = address;
    hasAddress = TRUE;
    this->port = port;
}
