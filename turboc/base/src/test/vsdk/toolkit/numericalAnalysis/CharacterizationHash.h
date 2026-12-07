#ifndef __CHARACTERIZATION_HASH__
#define __CHARACTERIZATION_HASH__

#include <string.h>
#include "vsdk/toolkit/common/VSDK.h"

/**
FNV-1a 64-bit hash of a stream of values, by their bytes (offset basis
14695981039346656037, prime 1099511628211). The tests of the numerical
analysis classes compare long output streams against hashes of the output of
the implementation before its immutable redesign (RenderPark, 2026), so any
change of a single bit of output fails the test

C++ port notes:
- Turbo C++ 3.0 has no 64 bit integer, so the hash is kept in two 32 bit
  words (`unsigned long`, reduced modulo 2^32 where `long` is wider), and
  is compared with the 64 bit constants of the cpp tests split in their
  high and low halves (`matches`). The multiplication by the FNV prime
  2^40 + 435 is done on 16 bit pieces.
- The initial value is the FNV-1a offset basis 14695981039346656037 =
  0xCBF29CE484222325, in its two halves.
- The values are hashed by the bytes the cpp tests hash on little-endian
  hosts, where the constants were taken: a double by its 8 bytes in
  little-endian order, an unsigned by the 4 bytes of its low 32 bits, also
  little-endian. So the same hashes come out on big-endian hosts too.
*/
class CharacterizationHash {
  public:
    CharacterizationHash(): high(0xCBF29CE4UL), low(0x84222325UL) {
    }

    void addDouble(double x) {
        unsigned char bytes[sizeof(double)];
        const unsigned short probe = 1;
        int i;
        memcpy(bytes, &x, sizeof(double));
        if ( *((const unsigned char *)&probe) == 1 ) {
            for ( i = 0; i < (int)sizeof(double); i++ ) {
                addByte(bytes[i]);
            }
        } else {
            for ( i = (int)sizeof(double) - 1; i >= 0; i-- ) {
                addByte(bytes[i]);
            }
        }
    }

    /** The 32 bit unsigned of the cpp tests: the low 32 bits of x */
    void addUnsigned(unsigned long x) {
        addByte((unsigned)(x & 0xFFUL));
        addByte((unsigned)((x >> 8) & 0xFFUL));
        addByte((unsigned)((x >> 16) & 0xFFUL));
        addByte((unsigned)((x >> 24) & 0xFFUL));
    }

    unsigned long getHigh() const {
        return high;
    }

    unsigned long getLow() const {
        return low;
    }

    /** True when the hash is the 64 bit value expectedHigh * 2^32 + expectedLow */
    BOOLEAN matches(unsigned long expectedHigh, unsigned long expectedLow) const {
        return high == (expectedHigh & 0xFFFFFFFFUL) && low == (expectedLow & 0xFFFFFFFFUL) ? TRUE : FALSE;
    }

  private:
    unsigned long high;
    unsigned long low;

    /**
    hash = (hash xor byte) * (2^40 + 435) modulo 2^64: low * 435 on two 16 bit
    pieces (each product below 2^26), its carry into the high word, and the
    shift by 40 bits, that moves the low word 8 bits into the high one
    */
    void addByte(unsigned value) {
        const unsigned long xored = (low ^ (unsigned long)(value & 0xFFU)) & 0xFFFFFFFFUL;
        const unsigned long product0 = (xored & 0xFFFFUL) * 435UL;
        const unsigned long product1 = ((xored >> 16) & 0xFFFFUL) * 435UL + (product0 >> 16);
        const unsigned long newLow = (((product1 & 0xFFFFUL) << 16) | (product0 & 0xFFFFUL)) & 0xFFFFFFFFUL;
        const unsigned long carry = product1 >> 16;
        high = (high * 435UL + carry + (xored << 8)) & 0xFFFFFFFFUL;
        low = newLow;
    }
};

#endif
