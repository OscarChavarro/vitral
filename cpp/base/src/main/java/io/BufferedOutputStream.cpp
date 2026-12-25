#include "java/io/BufferedOutputStream.h"
namespace java {

BufferedOutputStream::BufferedOutputStream(OutputStream *outputStreamRef):
    outputStreamRef(outputStreamRef)
{
}

BufferedOutputStream::~BufferedOutputStream() {
    dispose();
}

void
BufferedOutputStream::write(int value) {
    if (outputStreamRef == nullptr) {
        return;
    }
    outputStreamRef->write(value);
}

void
BufferedOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    if (outputStreamRef == nullptr) {
        return;
    }
    outputStreamRef->write(bufferRef, offset, length);
}

void
BufferedOutputStream::flush() {
    if (outputStreamRef == nullptr) {
        return;
    }
    outputStreamRef->flush();
}

void
BufferedOutputStream::close() {
    dispose();
}

void
BufferedOutputStream::dispose() {
    if (outputStreamRef == nullptr) {
        return;
    }
    outputStreamRef->dispose();
    outputStreamRef = nullptr;
}

}
