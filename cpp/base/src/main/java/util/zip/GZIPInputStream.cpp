#include "java/io/EOFException.h"
#include "java/util/zip/GZIPInputStream.h"
#include "java/util/zip/ZipException.h"

namespace java {

// The bits of the flags of a header
static const int HEADER_CHECKSUM = 2;
static const int EXTRA_FIELD = 4;
static const int FILE_NAME = 8;
static const int COMMENT = 16;
// The trailer of a member, and the smallest header and trailer of another one
static const int SMALLEST_REST = 26;

const int GZIPInputStream::GZIP_MAGIC;

GZIPInputStream::GZIPInputStream(InputStream *inputRef) :
    InflaterInputStream(inputRef, true, DEFAULT_SIZE), leftover(0), crc(), eos(false)
{
    readHeader();
}

GZIPInputStream::GZIPInputStream(InputStream *inputRef, int size) :
    InflaterInputStream(inputRef, true, size), leftover(0), crc(), eos(false)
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

int
GZIPInputStream::nextShort() {
    const int low = nextByte();
    return (nextByte() << 8) | low;
}

long long
GZIPInputStream::nextNumber() {
    const long long low = nextShort();
    return (static_cast<long long>(nextShort()) << 16) | low;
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
    const int first = nextHeaderByte();
    if ( ((nextHeaderByte() << 8) | first) != GZIP_MAGIC ) {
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
        const int low = nextHeaderByte();
        const int length = (nextHeaderByte() << 8) | low;
        for ( int j = 0; j < length; j++ ) {
            nextHeaderByte();
        }
    }
    // Both end with a zero
    for ( int flag = FILE_NAME; flag <= COMMENT; flag *= 2 ) {
        while ( (flags & flag) != 0 && nextHeaderByte() != 0 ) {
        }
    }
    if ( (flags & HEADER_CHECKSUM) != 0 ) {
        const int expected = static_cast<int>(crc.getValue() & 0xFFFF);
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
bool
GZIPInputStream::readTrailer() {
    const int remaining = inflaterRef->getRemaining();
    leftover = remaining;
    // The checksum and the size, modulo 2^32
    if ( nextNumber() != crc.getValue() || nextNumber() != (inflaterRef->getBytesWritten() & 0xFFFFFFFFLL) ) {
        throw ZipException("Corrupt GZIP trailer");
    }
    if ( inputRef->available() <= 0 && remaining <= SMALLEST_REST ) {
        return true;
    }
    try {
        readHeader();
    }
    catch ( const IOException & ) {
        return true;
    }
    inflaterRef->reset();
    if ( leftover > 0 ) {
        inflaterRef->setInput(buffer, bufferLength - leftover, leftover);
        leftover = 0;
    }
    return false;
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
    eos = true;
}

}
