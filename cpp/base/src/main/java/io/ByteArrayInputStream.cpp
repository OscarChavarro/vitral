#include <cstring>

#include "java/io/ByteArrayInputStream.h"
namespace java {

ByteArrayInputStream::ByteArrayInputStream(const unsigned char *bufferRef, int length):
    bufRef(bufferRef), pos(0), count(0), markedPosition(0)
{
    if ( bufferRef != nullptr && length > 0 ) {
        count = length;
    }
}

ByteArrayInputStream::ByteArrayInputStream(const unsigned char *bufferRef, int offset, int length):
    bufRef(bufferRef), pos(0), count(0), markedPosition(0)
{
    if ( bufferRef != nullptr && offset >= 0 && length > 0 ) {
        count = offset + length;
        pos = offset;
        markedPosition = offset;
    }
}

ByteArrayInputStream::~ByteArrayInputStream() {
}

int
ByteArrayInputStream::read() {
    if ( pos >= count ) {
        return -1;
    }
    return bufRef[pos++] & 0xff;
}

int
ByteArrayInputStream::read(unsigned char *bufferRef, int offset, int length) {
    if ( bufferRef == nullptr || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( pos >= count ) {
        return -1;
    }
    int n = count - pos;
    if ( length < n ) {
        n = length;
    }
    if ( n <= 0 ) {
        return 0;
    }
    std::memcpy(bufferRef + offset, bufRef + pos, static_cast<size_t>(n));
    pos += n;
    return n;
}

void
ByteArrayInputStream::close() {
}

void
ByteArrayInputStream::dispose() {
}

long
ByteArrayInputStream::skip(long n) {
    long k = count - pos;
    if ( n < k ) {
        k = n < 0 ? 0 : n;
    }
    pos += static_cast<int>(k);
    return k;
}

int
ByteArrayInputStream::available() {
    return count - pos;
}

bool
ByteArrayInputStream::markSupported() const {
    return true;
}

void
ByteArrayInputStream::mark(int /*readAheadLimit*/) {
    markedPosition = pos;
}

void
ByteArrayInputStream::reset() {
    pos = markedPosition;
}

}
