#include "java/io/DataOutputStream.h"

namespace java {

DataOutputStream::DataOutputStream(OutputStream *outputRef) : outputRef(outputRef) {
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
DataOutputStream::writeBoolean(bool value) {
    outputRef->write(value ? 1 : 0);
}

void
DataOutputStream::writeInt(int value) {
    const unsigned int bits = static_cast<unsigned int>(value);
    unsigned char bytes[4];
    for ( int i = 0; i < 4; i++ ) {
        bytes[i] = static_cast<unsigned char>((bits >> (24 - 8 * i)) & 0xFF);
    }
    outputRef->write(bytes, 0, 4);
}

void
DataOutputStream::writeLong(long long value) {
    const unsigned long long bits = static_cast<unsigned long long>(value);
    unsigned char bytes[8];
    for ( int i = 0; i < 8; i++ ) {
        bytes[i] = static_cast<unsigned char>((bits >> (56 - 8 * i)) & 0xFF);
    }
    outputRef->write(bytes, 0, 8);
}

void
DataOutputStream::flush() {
    outputRef->flush();
}

void
DataOutputStream::close() {
    outputRef->flush();
    outputRef->close();
}

}
