#include <math.h>

#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPoint.h"

// INT_MIN and INT_MAX of the int of 32 bits of the cpp port
static const long MINIMUM_32 = -0x7FFFFFFFL - 1L;
static const long MAXIMUM_32 = 0x7FFFFFFFL;

fixed_t FixedPoint::fromBits32(unsigned long bits)
{
    bits &= 0xFFFFFFFFUL;
    if ( bits >= 0x80000000UL ) {
        return -((long)(0xFFFFFFFFUL - bits)) - 1L;
    }
    return (long)bits;
}

/**
abs of an int of 32 bits, as the cpp port computes it: the absolute value
of INT_MIN is INT_MIN
*/
long FixedPoint::abs32(fixed_t value)
{
    if ( value == MINIMUM_32 ) {
        return value;
    }
    return value < 0 ? -value : value;
}

/**
C++ port note: ((int64_t)a * b) >> FixedPointDefs::FRACBITS, as an int, of the cpp port: the
bits 16 to 47 of the product of 64 bits. The product of the unsigned numbers
of 32 bits is made of the products of their halves of 16 bits, and the
product of the signed numbers subtracts from it the other operand shifted 32
bits for each negative one.
*/
fixed_t FixedPoint::fixedMul(fixed_t a, fixed_t b)
{
    unsigned long ua = ((unsigned long)a) & 0xFFFFFFFFUL;
    unsigned long ub = ((unsigned long)b) & 0xFFFFFFFFUL;
    unsigned long ah = ua >> 16;
    unsigned long al = ua & 0xFFFFUL;
    unsigned long bh = ub >> 16;
    unsigned long bl = ub & 0xFFFFUL;
    unsigned long result;

    result = ((ah * bh) << 16) & 0xFFFFFFFFUL;
    result = (result + ah * bl) & 0xFFFFFFFFUL;
    result = (result + al * bh) & 0xFFFFFFFFUL;
    result = (result + ((al * bl) >> 16)) & 0xFFFFFFFFUL;
    if ( a < 0 ) {
        result = (result - ((ub << 16) & 0xFFFFFFFFUL)) & 0xFFFFFFFFUL;
    }
    if ( b < 0 ) {
        result = (result - ((ua << 16) & 0xFFFFFFFFUL)) & 0xFFFFFFFFUL;
    }
    return fromBits32(result);
}

/**
C++ port note: ((int64_t)a << FixedPointDefs::FRACBITS) / b, as an int, of the cpp port. The
dividend has at most 48 bits and the quotient is computed in double
precision, then corrected to the quotient truncated towards zero with the
exact remainder (the products are below 2^53), and wrapped to 32 bits.
*/
fixed_t FixedPoint::fixedDiv(fixed_t a, fixed_t b)
{
    if ( (abs32(a) >> 14) >= abs32(b) ) {
        return (a ^ b) < 0 ? MINIMUM_32 : MAXIMUM_32;
    }
    else {
        double numerator = fabs((double)a) * 65536.0;
        double divisor = fabs((double)b);
        double quotient = floor(numerator / divisor);
        double remainder = numerator - quotient * divisor;
        unsigned long bits;

        if ( remainder < 0.0 ) {
            quotient -= 1.0;
        }
        else if ( remainder >= divisor ) {
            quotient += 1.0;
        }
        quotient = fmod(quotient, 4294967296.0);
        // Only numbers below 2^31 are converted (as old compilers do it,
        // through a signed long)
        if ( quotient >= 2147483648.0 ) {
            bits = ((unsigned long)(long)(quotient - 2147483648.0)) | 0x80000000UL;
        }
        else {
            bits = (unsigned long)(long)quotient;
        }
        if ( (a < 0) != (b < 0) ) {
            bits = (0UL - bits) & 0xFFFFFFFFUL;
        }
        return fromBits32(bits);
    }
}

const long FixedPointDefs::FRACUNIT = (1L << FixedPointDefs::FRACBITS);
