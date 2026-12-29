#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/EOFException.h"
#include "java/util/zip/GZIPInputStream.h"
#include "java/util/zip/ZipException.h"

// The bits of the flags of a header
enum { HEADER_CHECKSUM = 2 };
enum { EXTRA_FIELD = 4 };
enum { FILE_NAME = 8 };
enum { COMMENT = 16 };
// The trailer of a member, and the smallest header and trailer of another one
enum { SMALLEST_REST = 26 };

GZIPInputStream::GZIPInputStream(InputStream *inputRef) :
    InflaterInputStream(inputRef, TRUE, DEFAULT_SIZE), leftover(0), crc(), eos(FALSE)
{
    readHeader();
}

GZIPInputStream::GZIPInputStream(InputStream *inputRef, int size) :
    InflaterInputStream(inputRef, TRUE, size), leftover(0), crc(), eos(FALSE)
{
    readHeader();
}

int
GZIPInputStream::nextByte() {
    if ( leftover > 0 ) {
        const int value = buffer[bufferLength - leftover];
        leftover--;
        return value;
    }
    const int value = inputRef->read();
    if ( value == -1 ) {
        throw EOFException();
    }
    return value;
}

unsigned int
GZIPInputStream::nextShort() {
    const unsigned int low = nextByte();
    return (((unsigned int)(nextByte())) << 8) | low;
}

unsigned long
GZIPInputStream::nextNumber() {
    const unsigned long low = nextShort();
    return (((unsigned long)(nextShort())) << 16) | low;
}

int
GZIPInputStream::nextHeaderByte() {
    const int value = nextByte();
    crc.update(value);
    return value;
}

void
GZIPInputStream::readHeader() {
    crc.reset();
    const unsigned int first = nextHeaderByte();
    if ( ((((unsigned int)(nextHeaderByte())) << 8) | first) != ((unsigned int)(GZIP_MAGIC)) ) {
        throw ZipException("Not in GZIP format");
    }
    if ( nextHeaderByte() != 8 ) {
        throw ZipException("Unsupported compression method");
    }
    const int flags = nextHeaderByte();
    // Time, extra flags and operating system
    for ( int i = 0; i < 6; i++ ) {
        nextHeaderByte();
    }
    if ( (flags & EXTRA_FIELD) != 0 ) {
        const unsigned int low = nextHeaderByte();
        const unsigned int length = (((unsigned int)(nextHeaderByte())) << 8) | low;
        for ( unsigned int j = 0; j < length; j++ ) {
            nextHeaderByte();
        }
    }
    // Both end with a zero
    for ( int flag = FILE_NAME; flag <= COMMENT; flag *= 2 ) {
        while ( (flags & flag) != 0 && nextHeaderByte() != 0 ) {
        }
    }
    if ( (flags & HEADER_CHECKSUM) != 0 ) {
        const unsigned int expected = ((unsigned int)(crc.getValue() & 0xFFFFUL));
        if ( nextShort() != expected ) {
            throw ZipException("Corrupt GZIP header");
        }
    }
    crc.reset();
}

/**
Checks the end of a member.
@return true when no other one follows; other bytes are ignored, as in Java
*/
BOOLEAN
GZIPInputStream::readTrailer() {
    const int remaining = inflaterRef->getRemaining();
    leftover = remaining;
    // The checksum and the size, modulo 2^32
    if ( nextNumber() != crc.getValue() || nextNumber() != (((unsigned long)(inflaterRef->getBytesWritten())) & 0xFFFFFFFFUL) ) {
        throw ZipException("Corrupt GZIP trailer");
    }
    if ( inputRef->available() <= 0 && remaining <= SMALLEST_REST ) {
        return TRUE;
    }
    try {
        readHeader();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return TRUE;
    }
#endif
    inflaterRef->reset();
    if ( leftover > 0 ) {
        inflaterRef->setInput(buffer, bufferLength - leftover, leftover);
        leftover = 0;
    }
    return FALSE;
}

int
GZIPInputStream::read() {
    return InflaterInputStream::read();
}

int
GZIPInputStream::read(unsigned char *bufferRef, int offset, int length) {
    ensureOpen();
    while ( !eos ) {
        const int count = InflaterInputStream::read(bufferRef, offset, length);
        if ( count != -1 ) {
            crc.update(bufferRef, offset, count);
            return count;
        }
        eos = readTrailer();
    }
    return -1;
}

void
GZIPInputStream::close() {
    InflaterInputStream::close();
    eos = TRUE;
}
