#include "java/io/DataOutputStream.h"
#include "java/io/UTFDataFormatException.h"
#include "java/io/_ModifiedUtf8.h"
#include "java/lang/Double.h"
#include "java/lang/Float.h"

namespace java {

DataOutputStream::DataOutputStream(OutputStream *outputRef) :
    outputRef(outputRef),
    written(0),
    closed(false)
{
}

DataOutputStream::~DataOutputStream() {
}

void
DataOutputStream::count(int bytes) {
    const int maximum = 0x7FFFFFFF;
    written = bytes > maximum - written ? maximum : written + bytes;
}

void
DataOutputStream::writeBytesOf(unsigned long long bits, int size) {
    unsigned char bytes[8];
    for ( int i = 0; i < size; i++ ) {
        bytes[i] = static_cast<unsigned char>((bits >> (8 * (size - 1 - i))) & 0xFF);
    }
    write(bytes, 0, size);
}

void
DataOutputStream::write(int value) {
    outputRef->write(value);
    count(1);
}

void
DataOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    outputRef->write(bufferRef, offset, length);
    count(length);
}

void
DataOutputStream::writeByte(int value) {
    write(value & 0xFF);
}

void
DataOutputStream::writeBoolean(bool value) {
    write(value ? 1 : 0);
}

void
DataOutputStream::writeShort(int value) {
    writeBytesOf(static_cast<unsigned int>(value), 2);
}

void
DataOutputStream::writeChar(int value) {
    writeBytesOf(static_cast<unsigned int>(value), 2);
}

void
DataOutputStream::writeInt(int value) {
    writeBytesOf(static_cast<unsigned int>(value), 4);
}

void
DataOutputStream::writeLong(long long value) {
    writeBytesOf(static_cast<unsigned long long>(value), 8);
}

void
DataOutputStream::writeFloat(float value) {
    writeInt(Float::floatToIntBits(value));
}

void
DataOutputStream::writeDouble(double value) {
    writeLong(Double::doubleToLongBits(value));
}

void
DataOutputStream::writeBytes(const String &text) {
    /// BORROW: characters of the text; valid in this function; never deleted here.
    const unsigned char *nextRef = reinterpret_cast<const unsigned char *>(text.c_str());
    while ( *nextRef != 0 ) {
        const unsigned int code = _ModifiedUtf8::nextCode(&nextRef);
        if ( code >= 0x10000 ) {
            writeByte(static_cast<int>((code - 0x10000) >> 10));
        }
        writeByte(static_cast<int>(code));
    }
}

void
DataOutputStream::writeChars(const String &text) {
    /// BORROW: characters of the text; valid in this function; never deleted here.
    const unsigned char *nextRef = reinterpret_cast<const unsigned char *>(text.c_str());
    while ( *nextRef != 0 ) {
        const unsigned int code = _ModifiedUtf8::nextCode(&nextRef);
        if ( code >= 0x10000 ) {
            writeChar(static_cast<int>(0xD800 + ((code - 0x10000) >> 10)));
            writeChar(static_cast<int>(0xDC00 + ((code - 0x10000) & 0x3FF)));
        } else {
            writeChar(static_cast<int>(code));
        }
    }
}

void
DataOutputStream::writeUTF(const String &text) {
    const long long length = _ModifiedUtf8::encodedLength(text);
    if ( length > 65535 ) {
        throw UTFDataFormatException(String("encoded string too long: ") + String::valueOf(length) + " bytes");
    }
    writeShort(static_cast<int>(length));
    _ModifiedUtf8::encode(text, this);
}

void
DataOutputStream::flush() {
    outputRef->flush();
}

void
DataOutputStream::close() {
    if (closed) {
        return;
    }
    closed = true;
    try {
        outputRef->flush();
    }
    catch ( ... ) {
        // The first error is the one that counts
        try {
            outputRef->close();
        }
        catch ( ... ) {
        }
        throw;
    }
    outputRef->close();
}

int
DataOutputStream::size() const {
    return written;
}

}
