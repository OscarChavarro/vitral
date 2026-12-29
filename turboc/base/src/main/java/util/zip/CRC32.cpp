#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/util/zip/CRC32.h"

// The effect of each value of 4 bits, for the polynomial 0xEDB88320
static const unsigned long CRC_OF_NIBBLE[16] = {
    0x00000000UL, 0x1DB71064UL, 0x3B6E20C8UL, 0x26D930ACUL, 0x76DC4190UL, 0x6B6B51F4UL, 0x4DB26158UL, 0x5005713CUL,
    0xEDB88320UL, 0xF00F9344UL, 0xD6D6A3E8UL, 0xCB61B38CUL, 0x9B64C2B0UL, 0x86D3D2D4UL, 0xA00AE278UL, 0xBDBDF21CUL};

void
CRC32::update(int value) {
    unsigned long next = crc ^ 0xFFFFFFFFUL;
    next ^= ((unsigned long)(value & 0xFF));
    next = CRC_OF_NIBBLE[((int)(next & 15UL))] ^ (next >> 4);
    next = CRC_OF_NIBBLE[((int)(next & 15UL))] ^ (next >> 4);
    crc = next ^ 0xFFFFFFFFUL;
}

void
CRC32::update(const unsigned char *bytesRef, int offset, int length) {
    if ( bytesRef == NULL ) {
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

unsigned long
CRC32::getValue() const {
    return crc;
}

void
CRC32::reset() {
    crc = 0;
}
