#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/util/zip/CRC32.h"

namespace java {

// The effect of each value of 4 bits, for the polynomial 0xEDB88320
static const unsigned int CRC_OF_NIBBLE[16] = {
    0x00000000U, 0x1DB71064U, 0x3B6E20C8U, 0x26D930ACU, 0x76DC4190U, 0x6B6B51F4U, 0x4DB26158U, 0x5005713CU,
    0xEDB88320U, 0xF00F9344U, 0xD6D6A3E8U, 0xCB61B38CU, 0x9B64C2B0U, 0x86D3D2D4U, 0xA00AE278U, 0xBDBDF21CU};

void
CRC32::update(int value) {
    unsigned int next = crc ^ 0xFFFFFFFFU;
    next ^= static_cast<unsigned int>(value & 0xFF);
    next = CRC_OF_NIBBLE[next & 15U] ^ (next >> 4);
    next = CRC_OF_NIBBLE[next & 15U] ^ (next >> 4);
    crc = next ^ 0xFFFFFFFFU;
}

void
CRC32::update(const unsigned char *bytesRef, int offset, int length) {
    if ( bytesRef == nullptr ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw ArrayIndexOutOfBoundsException();
    }
    for ( int i = 0; i < length; i++ ) {
        update(bytesRef[offset + i]);
    }
}

void
CRC32::update(const unsigned char *bytesRef, int length) {
    update(bytesRef, 0, length);
}

long long
CRC32::getValue() const {
    return static_cast<long long>(crc);
}

void
CRC32::reset() {
    crc = 0;
}

}
