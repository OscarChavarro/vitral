#include <cstdlib>
#include <cstring>

#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/RuntimeException.h"
#include "java/lang/String.h"
namespace java {

ByteArrayOutputStream::ByteArrayOutputStream():
    buf(nullptr), count(0), capacity(0)
{
    ensureCapacity(32);
}

ByteArrayOutputStream::ByteArrayOutputStream(int initialSize):
    buf(nullptr), count(0), capacity(0)
{
    if ( initialSize < 0 ) {
        throw IllegalArgumentException(String("Negative initial size: ") + String::valueOf(initialSize));
    }
    ensureCapacity(initialSize > 0 ? initialSize : 1);
}

ByteArrayOutputStream::~ByteArrayOutputStream() {
    std::free(buf);
    buf = nullptr;
}

void
ByteArrayOutputStream::ensureCapacity(int minimumCapacity) {
    if ( minimumCapacity <= capacity ) {
        return;
    }
    int newCapacity = capacity > 0 ? capacity : 32;
    while ( newCapacity < minimumCapacity ) {
        if ( newCapacity > 0x3fffffff ) {
            newCapacity = minimumCapacity;
            break;
        }
        newCapacity *= 2;
    }
    /// OWN: handed to `buf`.
    unsigned char *grown = static_cast<unsigned char *>(std::realloc(buf, static_cast<size_t>(newCapacity)));
    if ( grown == nullptr ) {
        throw RuntimeException("ByteArrayOutputStream: out of memory");
    }
    buf = grown;
    capacity = newCapacity;
}

void
ByteArrayOutputStream::write(int value) {
    ensureCapacity(count + 1);
    buf[count++] = static_cast<unsigned char>(value & 0xff);
}

void
ByteArrayOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    if ( bufferRef == nullptr || offset < 0 || length <= 0 ) {
        return;
    }
    ensureCapacity(count + length);
    std::memcpy(buf + count, bufferRef + offset, static_cast<size_t>(length));
    count += length;
}

void
ByteArrayOutputStream::flush() {
}

void
ByteArrayOutputStream::close() {
}

void
ByteArrayOutputStream::dispose() {
}

int
ByteArrayOutputStream::size() const {
    return count;
}

const unsigned char *
ByteArrayOutputStream::toByteArray() const {
    return buf;
}

void
ByteArrayOutputStream::reset() {
    count = 0;
}

}
