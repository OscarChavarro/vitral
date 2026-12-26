#include <cstring>

#include "java/io/IOException.h"
#include "java/io/StringReader.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"

namespace java {

StringReader::StringReader(const String &text) :
    text(text), length(text.length()), next(0), marked(0), closed(false)
{
}

StringReader::~StringReader() {
}

void
StringReader::requireOpen() const {
    if ( closed ) {
        throw IOException("Stream closed");
    }
}

int
StringReader::read() {
    requireOpen();
    if ( next >= length ) {
        return -1;
    }
    return static_cast<unsigned char>(text.charAt(next++));
}

int
StringReader::read(char *bufferRef, int offset, int length) {
    requireOpen();
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return 0;
    }
    if ( next >= this->length ) {
        return -1;
    }
    int count = this->length - next;
    if ( count > length ) {
        count = length;
    }
    std::memcpy(bufferRef + offset, text.c_str() + next, static_cast<size_t>(count));
    next += count;
    return count;
}

long
StringReader::skip(long count) {
    requireOpen();
    if ( next >= length ) {
        return 0;
    }
    long skipped = length - next;
    if ( skipped > count ) {
        skipped = count;
    }
    if ( skipped < -next ) {
        skipped = -next;
    }
    next += static_cast<int>(skipped);
    return skipped;
}

void
StringReader::mark(int readAheadLimit) {
    if ( readAheadLimit < 0 ) {
        throw IllegalArgumentException("Read-ahead limit < 0");
    }
    requireOpen();
    marked = next;
}

void
StringReader::reset() {
    requireOpen();
    next = marked;
}

void
StringReader::close() {
    closed = true;
}

}
