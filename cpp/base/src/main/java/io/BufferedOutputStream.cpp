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
    /// BORROW: stream of the caller; valid in this function; never deleted here.
    OutputStream *closingRef = outputStreamRef;
    if (closingRef == nullptr) {
        return;
    }
    outputStreamRef = nullptr;
    try {
        closingRef->flush();
    }
    catch ( ... ) {
        // The first error is the one that counts
        try {
            closingRef->close();
        }
        catch ( ... ) {
        }
        throw;
    }
    closingRef->close();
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
