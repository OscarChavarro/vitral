#include <string.h>

#include "java/io/IOException.h"
#include "java/io/PushbackInputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"

PushbackInputStream::PushbackInputStream(InputStream *inputRef, int size) :
    inputRef(inputRef), pushed(NULL), size(size), position(size)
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
    if ( inputRef == NULL ) {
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
        memcpy(bufferRef + offset, pushed + position, ((size_t)(count)));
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
    const unsigned char byte = ((unsigned char)(value));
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
    memcpy(pushed + position, bufferRef + offset, ((size_t)(length)));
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
    position += ((int)(skipped));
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
    if ( inputRef == NULL ) {
        return;
    }
    inputRef->close();
    inputRef = NULL;
}

void
PushbackInputStream::dispose() {
}
