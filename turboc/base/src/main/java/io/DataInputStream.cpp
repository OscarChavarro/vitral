#include <limits.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/DataInputStream.h"
#include "java/io/EOFException.h"
#include "java/io/UTFDataFormatException.h"
#include "java/io/_ModifiedUtf8.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/Objects.h"

DataInputStream::DataInputStream(InputStream *inputRef) : inputRef(inputRef), peeked(-1) {
}

DataInputStream::~DataInputStream() {
}

int
DataInputStream::read() {
    if ( peeked >= 0 ) {
        const int value = peeked;
        peeked = -1;
        return value;
    }
    return inputRef->read();
}

int
DataInputStream::read(unsigned char *bufferRef, int offset, int length) {
    if ( peeked >= 0 && length > 0 ) {
        bufferRef[offset] = (unsigned char)read();
        const int count = length > 1 ? inputRef->read(bufferRef, offset + 1, length - 1) : 0;
        return count >= 0 ? count + 1 : 1;
    }
    return inputRef->read(bufferRef, offset, length);
}

int
DataInputStream::readUnsignedByte() {
    const int value = read();
    if ( value < 0 ) {
        throw EOFException();
    }
    return value;
}

signed char
DataInputStream::readByte() {
    return ((signed char)(readUnsignedByte()));
}

BOOLEAN
DataInputStream::readBoolean() {
    return readUnsignedByte() != 0;
}

short
DataInputStream::readShort() {
    return (short)readUnsignedShort();
}

long
DataInputStream::readUnsignedShort() {
    const long high = readUnsignedByte();
    const long low = readUnsignedByte();
    return (high << 8) | low;
}

unsigned short
DataInputStream::readChar() {
    return (unsigned short)readUnsignedShort();
}

long
DataInputStream::readInt() {
    unsigned long value = 0;
    for ( int i = 0; i < 4; i++ ) {
        value = (value << 8) | (unsigned long)readUnsignedByte();
    }
    return vsdkJavaInt(value);
}

long long
DataInputStream::readLong() {
    unsigned long long value = 0;
    for ( int i = 0; i < 8; i++ ) {
        value = (value << 8) | ((unsigned long long)(readUnsignedByte()));
    }
    return ((long long)(value));
}

float
DataInputStream::readFloat() {
    // The bits of a `float` in an integer with the same size
#ifdef __TURBOC__
    const long bits = readInt();
#else
    const int bits = (int)readInt();
#endif
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

double
DataInputStream::readDouble() {
    // The bytes of the number, little endian as every target of the port
    // (Turbo C++ has no integer of 64 bits)
    unsigned char bytes[8];
    for ( int i = 7; i >= 0; i-- ) {
        bytes[i] = (unsigned char)readUnsignedByte();
    }
    double value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

String
DataInputStream::readLine() {
    StringBuilder line;
    int value = read();
    while ( value >= 0 && value != '\n' && value != '\r' ) {
        if ( value >= 0x80 || value == 0 ) {
            line.append((char)(0xC0 | (value >> 6)));
            line.append((char)(0x80 | (value & 0x3F)));
        }
        else {
            line.append((char)value);
        }
        value = read();
    }
    if ( value == '\r' ) {
        const int next = read();
        if ( next != '\n' ) {
            peeked = next;
        }
    }
    return line.toString();
}

String
DataInputStream::readUTF() {
    const long longLength = readUnsignedShort();
    if ( longLength >= INT_MAX ) {
        throw UTFDataFormatException("encoded string too long");
    }
    const int length = (int)longLength;
    ByteArrayOutputStream bytes(length + 1);
    unsigned char part[256];
    while ( bytes.size() < length ) {
        const int rest = length - bytes.size();
        const int size = rest < (int)sizeof(part) ? rest : (int)sizeof(part);
        readFully(part, 0, size);
        bytes.write(part, 0, size);
    }
    return _ModifiedUtf8::decode(bytes.toByteArray(), length);
}

int
DataInputStream::skipBytes(int count) {
    int total = 0;
    while ( total < count ) {
        const int part = (int)skip(count - total);
        if ( part <= 0 ) {
            break;
        }
        total += part;
    }
    return total;
}

void
DataInputStream::readFully(unsigned char *bufferRef, int offset, int length) {
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    int count = 0;
    while ( count < length ) {
        const int part = read(bufferRef, offset + count, length - count);
        if ( part < 0 ) {
            throw EOFException();
        }
        count += part;
    }
}

long
DataInputStream::skip(long count) {
    if ( peeked >= 0 && count > 0 ) {
        peeked = -1;
        return 1 + inputRef->skip(count - 1);
    }
    return inputRef->skip(count);
}

int
DataInputStream::available() {
    return inputRef->available() + (peeked >= 0 ? 1 : 0);
}

void
DataInputStream::close() {
    inputRef->close();
}

void
DataInputStream::dispose() {
}
