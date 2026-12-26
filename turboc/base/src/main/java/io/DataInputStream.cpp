#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/DataInputStream.h"
#include "java/io/EOFException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/Objects.h"

DataInputStream::DataInputStream(InputStream *inputRef) : inputRef(inputRef) {
}

DataInputStream::~DataInputStream() {
}

int
DataInputStream::read() {
    return inputRef->read();
}

int
DataInputStream::read(unsigned char *bufferRef, int offset, int length) {
    return inputRef->read(bufferRef, offset, length);
}

int
DataInputStream::readUnsignedByte() {
    const int value = inputRef->read();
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
    const int high = readUnsignedByte();
    const int low = readUnsignedByte();
    return (short)((high << 8) | low);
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

void
DataInputStream::readFully(unsigned char *bufferRef, int offset, int length) {
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    int count = 0;
    while ( count < length ) {
        const int part = inputRef->read(bufferRef, offset + count, length - count);
        if ( part < 0 ) {
            throw EOFException();
        }
        count += part;
    }
}

long
DataInputStream::skip(long count) {
    return inputRef->skip(count);
}

int
DataInputStream::available() {
    return inputRef->available();
}

void
DataInputStream::close() {
    inputRef->close();
}

void
DataInputStream::dispose() {
}
