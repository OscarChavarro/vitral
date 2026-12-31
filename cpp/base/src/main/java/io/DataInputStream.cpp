#include "java/io/ByteArrayOutputStream.h"
#include "java/io/DataInputStream.h"
#include "java/io/EOFException.h"
#include "java/io/_ModifiedUtf8.h"
#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"

namespace java {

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
        bufferRef[offset] = static_cast<unsigned char>(read());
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
    return static_cast<signed char>(readUnsignedByte());
}

bool
DataInputStream::readBoolean() {
    return readUnsignedByte() != 0;
}

int
DataInputStream::readUnsignedShort() {
    const int high = readUnsignedByte();
    const int low = readUnsignedByte();
    return (high << 8) | low;
}

short
DataInputStream::readShort() {
    return static_cast<short>(readUnsignedShort());
}

unsigned short
DataInputStream::readChar() {
    return static_cast<unsigned short>(readUnsignedShort());
}

int
DataInputStream::readInt() {
    unsigned int value = 0;
    for ( int i = 0; i < 4; i++ ) {
        value = (value << 8) | static_cast<unsigned int>(readUnsignedByte());
    }
    return static_cast<int>(value);
}

long long
DataInputStream::readLong() {
    unsigned long long value = 0;
    for ( int i = 0; i < 8; i++ ) {
        value = (value << 8) | static_cast<unsigned long long>(readUnsignedByte());
    }
    return static_cast<long long>(value);
}

float
DataInputStream::readFloat() {
    return Float::intBitsToFloat(readInt());
}

double
DataInputStream::readDouble() {
    return Double::longBitsToDouble(readLong());
}

String
DataInputStream::readLine() {
    StringBuilder line;
    int value = read();
    while ( value >= 0 && value != '\n' && value != '\r' ) {
        if ( value >= 0x80 || value == 0 ) {
            line.append(static_cast<char>(0xC0 | (value >> 6)));
            line.append(static_cast<char>(0x80 | (value & 0x3F)));
        } else {
            line.append(static_cast<char>(value));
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
    const int length = readUnsignedShort();
    ByteArrayOutputStream bytes(length + 1);
    unsigned char part[256];
    while ( bytes.size() < length ) {
        const int rest = length - bytes.size();
        const int size = rest < static_cast<int>(sizeof(part)) ? rest : static_cast<int>(sizeof(part));
        readFully(part, 0, size);
        bytes.write(part, 0, size);
    }
    return _ModifiedUtf8::decode(bytes.toByteArray(), length);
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

int
DataInputStream::skipBytes(int count) {
    int total = 0;
    while ( total < count ) {
        const int part = static_cast<int>(skip(count - total));
        if ( part <= 0 ) {
            break;
        }
        total += part;
    }
    return total;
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

}
