#include <stddef.h>
#include "java/io/BufferedOutputStream.h"

BufferedOutputStream::BufferedOutputStream(OutputStream *outputStreamRef):
    outputStreamRef(outputStreamRef)
{
}

BufferedOutputStream::~BufferedOutputStream() {
    dispose();
}

void
BufferedOutputStream::write(int value) {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->write(value);
}

void
BufferedOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->write(bufferRef, offset, length);
}

void
BufferedOutputStream::flush() {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->flush();
}

void
BufferedOutputStream::close() {
    /// BORROW: stream of the caller; valid in this function; never deleted here.
    OutputStream *closingRef = outputStreamRef;
    if (closingRef == NULL) {
        return;
    }
    outputStreamRef = NULL;
#ifndef VSDK_WITHOUT_EXCEPTIONS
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
#else
    closingRef->flush();
#endif
    closingRef->close();
}

void
BufferedOutputStream::dispose() {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->dispose();
    outputStreamRef = NULL;
}

