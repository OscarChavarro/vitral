#include "java/io/IOException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/zip/GZIPInputStream.h"

#ifdef VITRAL_WITH_ZLIB

#include "java/io/EOFException.h"
#include "java/util/zip/ZipException.h"
#include "java/util/zip/_GzipInflater.h"

namespace java {

_GzipInflater::_GzipInflater(InputStream *inputRef) :
    inputRef(inputRef), checksum(0), count(0), headerChecksum(0), memberEnded(false)
{
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    stream.next_in = Z_NULL;
    stream.avail_in = 0;
    // Negative window bits: the data without header, which is read here
    if ( inflateInit2(&stream, -MAX_WBITS) != Z_OK ) {
        throw ZipException("zlib can not start");
    }
    try {
        readHeader();
    }
    catch ( ... ) {
        // The destructor does not run
        inflateEnd(&stream);
        throw;
    }
}

_GzipInflater::~_GzipInflater() {
    inflateEnd(&stream);
}

/**
Reads the next compressed bytes when all the others were used.
@return false at the end of the stream
*/
bool
_GzipInflater::fill() {
    if ( stream.avail_in > 0 ) {
        return true;
    }
    const int length = inputRef->read(input, 0, BLOCK);
    if ( length <= 0 ) {
        return false;
    }
    stream.next_in = input;
    stream.avail_in = static_cast<uInt>(length);
    return true;
}

int
_GzipInflater::nextByte() {
    if ( !fill() ) {
        throw EOFException();
    }
    stream.avail_in--;
    return *stream.next_in++;
}

int
_GzipInflater::nextHeaderByte() {
    const unsigned char value = static_cast<unsigned char>(nextByte());
    headerChecksum = crc32(headerChecksum, &value, 1);
    return value;
}

unsigned long
_GzipInflater::nextTrailerNumber() {
    unsigned long value = 0;
    for ( int i = 0; i < 4; i++ ) {
        value |= static_cast<unsigned long>(nextByte()) << (8 * i);
    }
    return value;
}

void
_GzipInflater::readHeader() {
    headerChecksum = crc32(0L, Z_NULL, 0);
    const int first = nextHeaderByte();
    if ( nextHeaderByte() != 0x8b || first != 0x1f ) {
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
    if ( (flags & 4) != 0 ) {
        // An extra field, with its length
        const int low = nextHeaderByte();
        const int length = low + 256 * nextHeaderByte();
        for ( int j = 0; j < length; j++ ) {
            nextHeaderByte();
        }
    }
    // The name of the file and a comment, both ended by a zero
    for ( int flag = 8; flag <= 16; flag *= 2 ) {
        if ( (flags & flag) != 0 ) {
            while ( nextHeaderByte() != 0 ) {
            }
        }
    }
    if ( (flags & 2) != 0 ) {
        const unsigned long expected = headerChecksum & 0xFFFF;
        const int low = nextByte();
        if ( static_cast<unsigned long>(low + 256 * nextByte()) != expected ) {
            throw ZipException("Corrupt GZIP header");
        }
    }
    checksum = crc32(0L, Z_NULL, 0);
    count = 0;
}

/**
Checks the end of a member.
@return true when another one follows; other bytes are ignored, as in Java
*/
bool
_GzipInflater::readTrailer() {
    const unsigned long expectedChecksum = nextTrailerNumber();
    const unsigned long expectedCount = nextTrailerNumber();
    if ( expectedChecksum != checksum || expectedCount != (count & 0xFFFFFFFFUL) ) {
        throw ZipException("Corrupt GZIP trailer");
    }
    if ( stream.avail_in == 0 && inputRef->available() <= 0 ) {
        return false;
    }
    try {
        readHeader();
    }
    catch ( const IOException & ) {
        return false;
    }
    inflateReset(&stream);
    return true;
}

int
_GzipInflater::read(unsigned char *bufferRef, int length) {
    while ( true ) {
        if ( memberEnded ) {
            memberEnded = false;
            if ( !readTrailer() ) {
                return -1;
            }
        }
        if ( !fill() ) {
            throw EOFException("Unexpected end of ZLIB input stream");
        }
        stream.next_out = bufferRef;
        stream.avail_out = static_cast<uInt>(length);
        const int status = inflate(&stream, Z_NO_FLUSH);
        const int written = length - static_cast<int>(stream.avail_out);
        checksum = crc32(checksum, bufferRef, static_cast<uInt>(written));
        count += static_cast<unsigned long>(written);
        memberEnded = status == Z_STREAM_END;
        if ( status == Z_DATA_ERROR ) {
            throw ZipException(stream.msg != Z_NULL ? stream.msg : "Invalid ZLIB data format");
        }
        if ( status != Z_OK && status != Z_STREAM_END && status != Z_BUF_ERROR ) {
            throw ZipException("zlib can not inflate");
        }
        if ( written > 0 ) {
            return written;
        }
    }
}

GZIPInputStream::GZIPInputStream(InputStream *inputRef) :
    inputRef(inputRef), inflater(new _GzipInflater(inputRef)), ended(false)
{
}

GZIPInputStream::~GZIPInputStream() {
    delete inflater;
}

int
GZIPInputStream::read(unsigned char *bufferRef, int offset, int length) {
    requireOpen();
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( ended ) {
        return -1;
    }
    if ( length == 0 ) {
        return 0;
    }
    const int count = inflater->read(bufferRef + offset, length);
    ended = count < 0;
    return count;
}

#else

#include "java/lang/UnsupportedOperationException.h"

namespace java {

GZIPInputStream::GZIPInputStream(InputStream *inputRef) : inputRef(inputRef), inflater(nullptr), ended(true) {
    throw UnsupportedOperationException("Vitral was built without zlib");
}

GZIPInputStream::~GZIPInputStream() {
}

int
GZIPInputStream::read(unsigned char *, int, int) {
    return -1;
}

#endif

void
GZIPInputStream::requireOpen() const {
    if ( inputRef == nullptr ) {
        throw IOException("Stream closed");
    }
}

int
GZIPInputStream::read() {
    unsigned char value = 0;
    return read(&value, 0, 1) == 1 ? value : -1;
}

int
GZIPInputStream::available() {
    requireOpen();
    return ended ? 0 : 1;
}

void
GZIPInputStream::close() {
    if ( inputRef == nullptr ) {
        return;
    }
    inputRef->close();
    inputRef = nullptr;
}

void
GZIPInputStream::dispose() {
}

}
