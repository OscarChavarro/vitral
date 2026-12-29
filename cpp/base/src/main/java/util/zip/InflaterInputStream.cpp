#include "java/io/EOFException.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/util/zip/DataFormatException.h"
#include "java/util/zip/InflaterInputStream.h"
#include "java/util/zip/ZipException.h"

namespace java {

/// OWN (return): new array; the caller deletes it.
/// BORROW: `inputRef`: valid during the call; never deleted here.
static unsigned char *
createBuffer(const InputStream *inputRef, bool hasInflater, int size) {
    if ( inputRef == nullptr || !hasInflater ) {
        throw NullPointerException();
    }
    if ( size <= 0 ) {
        throw IllegalArgumentException("buffer size <= 0");
    }
    return new unsigned char[size];
}

InflaterInputStream::InflaterInputStream(InputStream *inputRef, bool nowrap, int size) :
    ownInflater(nullptr), bufferSize(size), closed(false), endReached(false), inputRef(inputRef),
    inflaterRef(nullptr), buffer(createBuffer(inputRef, true, size)), bufferLength(0)
{
    try {
        ownInflater = new Inflater(nowrap);
    }
    catch ( ... ) {
        // The destructor does not run
        delete[] buffer;
        throw;
    }
    inflaterRef = ownInflater;
}

InflaterInputStream::InflaterInputStream(InputStream *inputRef) :
    ownInflater(nullptr), bufferSize(DEFAULT_SIZE), closed(false), endReached(false), inputRef(inputRef),
    inflaterRef(nullptr), buffer(createBuffer(inputRef, true, DEFAULT_SIZE)), bufferLength(0)
{
    try {
        ownInflater = new Inflater();
    }
    catch ( ... ) {
        delete[] buffer;
        throw;
    }
    inflaterRef = ownInflater;
}

InflaterInputStream::InflaterInputStream(InputStream *inputRef, Inflater *inflaterRef) :
    ownInflater(nullptr), bufferSize(DEFAULT_SIZE), closed(false), endReached(false), inputRef(inputRef),
    inflaterRef(inflaterRef), buffer(createBuffer(inputRef, inflaterRef != nullptr, DEFAULT_SIZE)), bufferLength(0)
{
}

InflaterInputStream::InflaterInputStream(InputStream *inputRef, Inflater *inflaterRef, int size) :
    ownInflater(nullptr), bufferSize(size), closed(false), endReached(false), inputRef(inputRef),
    inflaterRef(inflaterRef), buffer(createBuffer(inputRef, inflaterRef != nullptr, size)), bufferLength(0)
{
}

InflaterInputStream::~InflaterInputStream() {
    delete ownInflater;
    delete[] buffer;
}

void
InflaterInputStream::ensureOpen() const {
    if ( closed ) {
        throw IOException("Stream closed");
    }
}

void
InflaterInputStream::fill() {
    ensureOpen();
    bufferLength = inputRef->read(buffer, 0, bufferSize);
    if ( bufferLength < 0 ) {
        throw EOFException("Unexpected end of ZLIB input stream");
    }
    inflaterRef->setInput(buffer, 0, bufferLength);
}

int
InflaterInputStream::read() {
    unsigned char value = 0;
    return read(&value, 0, 1) == -1 ? -1 : value;
}

int
InflaterInputStream::read(unsigned char *bufferRef, int offset, int length) {
    ensureOpen();
    if ( bufferRef == nullptr ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return 0;
    }
    try {
        int count = inflaterRef->inflate(bufferRef, offset, length);
        while ( count == 0 ) {
            if ( inflaterRef->finished() || inflaterRef->needsDictionary() ) {
                endReached = true;
                return -1;
            }
            if ( inflaterRef->needsInput() ) {
                fill();
            }
            count = inflaterRef->inflate(bufferRef, offset, length);
        }
        return count;
    }
    catch ( const DataFormatException &problem ) {
        const String message = problem.getMessage();
        throw ZipException(message.isEmpty() ? String("Invalid ZLIB data format") : message);
    }
}

int
InflaterInputStream::available() {
    ensureOpen();
    endReached = endReached || inflaterRef->finished();
    return endReached ? 0 : 1;
}

long
InflaterInputStream::skip(long count) {
    if ( count < 0 ) {
        throw IllegalArgumentException("negative skip length");
    }
    ensureOpen();
    unsigned char discarded[DEFAULT_SIZE];
    // As Java, which counts them with an int
    const long largest = 0x7FFFFFFFL;
    const long total = count < largest ? count : largest;
    long skipped = 0;
    while ( skipped < total ) {
        const long left = total - skipped;
        const int wanted = left < DEFAULT_SIZE ? static_cast<int>(left) : static_cast<int>(DEFAULT_SIZE);
        const int given = read(discarded, 0, wanted);
        if ( given == -1 ) {
            endReached = true;
            break;
        }
        skipped += given;
    }
    return skipped;
}

void
InflaterInputStream::close() {
    if ( closed ) {
        return;
    }
    if ( ownInflater != nullptr ) {
        ownInflater->end();
    }
    inputRef->close();
    closed = true;
}

bool
InflaterInputStream::markSupported() const {
    return false;
}

void
InflaterInputStream::mark(int) {
}

void
InflaterInputStream::reset() {
    throw IOException("mark/reset not supported");
}

}
