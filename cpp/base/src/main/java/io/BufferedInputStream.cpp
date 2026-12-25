#include "java/io/BufferedInputStream.h"
namespace java {

BufferedInputStream::BufferedInputStream(InputStream *inputStreamRef):
    inputStreamRef(inputStreamRef)
{
}

BufferedInputStream::~BufferedInputStream() {
    dispose();
}

int
BufferedInputStream::read() {
    if ( inputStreamRef == nullptr ) {
        return -1;
    }
    return inputStreamRef->read();
}

int
BufferedInputStream::read(unsigned char *bufferRef, int offset, int length) {
    if ( inputStreamRef == nullptr ) {
        return -1;
    }
    return inputStreamRef->read(bufferRef, offset, length);
}

void
BufferedInputStream::close() {
    dispose();
}

void
BufferedInputStream::dispose() {
    if ( inputStreamRef == nullptr ) {
        return;
    }
    inputStreamRef->dispose();
    inputStreamRef = nullptr;
}

}
