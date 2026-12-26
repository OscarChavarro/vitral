#include <cstring>

#include "java/io/IOException.h"
#include "java/io/PushbackInputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"

namespace java {

PushbackInputStream::PushbackInputStream(InputStream *inputRef, int size) :
    inputRef(inputRef), pushed(nullptr), size(size), position(size)
{
    if ( size <= 0 ) {
        throw IllegalArgumentException("size <= 0");
    }
    pushed = new unsigned char[size];
}

PushbackInputStream::~PushbackInputStream() {
    delete[] pushed;
}

void
PushbackInputStream::requireOpen() const {
    if ( inputRef == nullptr ) {
        throw IOException("Stream closed");
    }
}

int
PushbackInputStream::read() {
    requireOpen();
    if ( position < size ) {
        return pushed[position++];
    }
    return inputRef->read();
}

int
PushbackInputStream::read(unsigned char *bufferRef, int offset, int length) {
    requireOpen();
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length == 0 ) {
        return 0;
    }
    int count = size - position;
    if ( count > length ) {
        count = length;
    }
    if ( count > 0 ) {
        std::memcpy(bufferRef + offset, pushed + position, static_cast<size_t>(count));
        position += count;
    }
    if ( count == length ) {
        return count;
    }
    const int part = inputRef->read(bufferRef, offset + count, length - count);
    if ( part < 0 ) {
        return count == 0 ? -1 : count;
    }
    return count + part;
}

void
PushbackInputStream::unread(int value) {
    const unsigned char byte = static_cast<unsigned char>(value);
    unread(&byte, 0, 1);
}

void
PushbackInputStream::unread(const unsigned char *bufferRef, int offset, int length) {
    requireOpen();
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length > position ) {
        throw IOException("Push back buffer is full");
    }
    position -= length;
    std::memcpy(pushed + position, bufferRef + offset, static_cast<size_t>(length));
}

long
PushbackInputStream::skip(long count) {
    requireOpen();
    if ( count <= 0 ) {
        return 0;
    }
    long skipped = size - position;
    if ( skipped > count ) {
        skipped = count;
    }
    position += static_cast<int>(skipped);
    if ( skipped < count ) {
        skipped += inputRef->skip(count - skipped);
    }
    return skipped;
}

int
PushbackInputStream::available() {
    requireOpen();
    return size - position + inputRef->available();
}

void
PushbackInputStream::close() {
    if ( inputRef == nullptr ) {
        return;
    }
    inputRef->close();
    inputRef = nullptr;
}

void
PushbackInputStream::dispose() {
}

}
