#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/DataOutputStream.h"
#include "java/io/UTFDataFormatException.h"
#include "java/io/_ModifiedUtf8.h"

DataOutputStream::DataOutputStream(OutputStream *outputRef) : outputRef(outputRef), written(0), closed(FALSE) {
}

DataOutputStream::~DataOutputStream() {
}

void
DataOutputStream::count(int bytes) {
    const long maximum = 0x7FFFFFFFL;
    written = bytes > maximum - written ? maximum : written + bytes;
}

void
DataOutputStream::writeBytesOf(unsigned long bits, int size) {
    unsigned char bytes[4];
    for ( int i = 0; i < size; i++ ) {
        bytes[i] = (unsigned char)((bits >> (8 * (size - 1 - i))) & 0xFF);
    }
    write(bytes, 0, size);
}

/// BORROW: `bytesRef`: valid during the call; never deleted here.
void
DataOutputStream::writeReversed(const unsigned char *bytesRef, int size) {
    unsigned char bytes[8];
    for ( int i = 0; i < size; i++ ) {
        bytes[i] = bytesRef[size - 1 - i];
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
DataOutputStream::writeBoolean(BOOLEAN value) {
    write(value ? 1 : 0);
}

void
DataOutputStream::writeShort(int value) {
    writeBytesOf((unsigned long)value, 2);
}

void
DataOutputStream::writeChar(int value) {
    writeBytesOf((unsigned long)value, 2);
}

void
DataOutputStream::writeInt(long value) {
    writeBytesOf((unsigned long)value, 4);
}

void
DataOutputStream::writeLong(long long value) {
    unsigned char bytes[8];
    for ( int i = 0; i < 8; i++ ) {
        const int shift = 56 - 8 * i;
        // The `long long` of Turbo C++ has 32 bits: the others repeat the sign
        if ( shift >= 8 * (int)sizeof(value) ) {
            bytes[i] = (unsigned char)(value < 0 ? 0xFF : 0);
        }
        else {
            bytes[i] = (unsigned char)((value >> shift) & 0xFF);
        }
    }
    write(bytes, 0, 8);
}

void
DataOutputStream::writeFloat(float value) {
    unsigned char bytes[4];
    memcpy(bytes, &value, sizeof(bytes));
    if ( value != value ) {
        // One NaN for all, as Java
        writeBytesOf(0x7FC00000UL, 4);
        return;
    }
    writeReversed(bytes, 4);
}

void
DataOutputStream::writeDouble(double value) {
    unsigned char bytes[8];
    memcpy(bytes, &value, sizeof(bytes));
    if ( value != value ) {
        writeBytesOf(0x7FF80000UL, 4);
        writeBytesOf(0UL, 4);
        return;
    }
    writeReversed(bytes, 8);
}

void
DataOutputStream::writeBytes(const String &text) {
    /// BORROW: characters of the text; valid in this function; never deleted here.
    const unsigned char *nextRef = (const unsigned char *)text.c_str();
    while ( *nextRef != 0 ) {
        const unsigned long code = _ModifiedUtf8::nextCode(&nextRef);
        if ( code >= 0x10000UL ) {
            writeByte((int)(((code - 0x10000UL) >> 10) & 0xFF));
        }
        writeByte((int)(code & 0xFF));
    }
}

void
DataOutputStream::writeChars(const String &text) {
    /// BORROW: characters of the text; valid in this function; never deleted here.
    const unsigned char *nextRef = (const unsigned char *)text.c_str();
    while ( *nextRef != 0 ) {
        const unsigned long code = _ModifiedUtf8::nextCode(&nextRef);
        if ( code >= 0x10000UL ) {
            writeBytesOf(0xD800UL + ((code - 0x10000UL) >> 10), 2);
            writeBytesOf(0xDC00UL + ((code - 0x10000UL) & 0x3FF), 2);
        }
        else {
            writeBytesOf(code, 2);
        }
    }
}

void
DataOutputStream::writeUTF(const String &text) {
    const long length = _ModifiedUtf8::encodedLength(text);
    if ( length > 65535L ) {
        throw UTFDataFormatException(String("encoded string too long: ") + String::valueOf(length) + " bytes");
    }
    writeBytesOf((unsigned long)length, 2);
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
    closed = TRUE;
#ifndef VSDK_WITHOUT_EXCEPTIONS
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
#else
    outputRef->flush();
#endif
    outputRef->close();
}

long
DataOutputStream::size() const {
    return written;
}
