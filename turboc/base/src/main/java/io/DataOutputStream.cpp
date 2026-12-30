#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/DataOutputStream.h"

DataOutputStream::DataOutputStream(OutputStream *outputRef) : outputRef(outputRef), closed(FALSE) {
}

DataOutputStream::~DataOutputStream() {
}

void
DataOutputStream::write(int value) {
    outputRef->write(value);
}

void
DataOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    outputRef->write(bufferRef, offset, length);
}

void
DataOutputStream::writeByte(int value) {
    outputRef->write(value & 0xFF);
}

void
DataOutputStream::writeBoolean(BOOLEAN value) {
    outputRef->write(value ? 1 : 0);
}

void
DataOutputStream::writeInt(long value) {
    const unsigned long bits = (unsigned long)value;
    unsigned char bytes[4];
    for ( int i = 0; i < 4; i++ ) {
        bytes[i] = ((unsigned char)((bits >> (24 - 8 * i)) & 0xFF));
    }
    outputRef->write(bytes, 0, 4);
}

void
DataOutputStream::writeLong(long long value) {
    const unsigned long long bits = ((unsigned long long)(value));
    unsigned char bytes[8];
    for ( int i = 0; i < 8; i++ ) {
        bytes[i] = ((unsigned char)((bits >> (56 - 8 * i)) & 0xFF));
    }
    outputRef->write(bytes, 0, 8);
}

void
DataOutputStream::flush() {
    outputRef->flush();
}

void
DataOutputStream::close() {
    if (closed) {
        return;
    }
    closed = TRUE;
#ifndef VSDK_WITHOUT_EXCEPTIONS
    try {
        outputRef->flush();
    }
    catch ( ... ) {
        // The first error is the one that counts
        try {
            outputRef->close();
        }
        catch ( ... ) {
        }
        throw;
    }
#else
    outputRef->flush();
#endif
    outputRef->close();
}
