#ifndef __VSDK_FIXED_POINT__
#define __VSDK_FIXED_POINT__

#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"

/**
The arithmetic of the fixed point numbers of FixedPointDefs.h, as the Doom engine does it

C++ port note: without the integers of 64 bits of the cpp port (Turbo C++
3.0 has none), fixedMul multiplies the halves of 16 bits of its operands and
fixedDiv divides in double precision (exact: the dividend has 48 bits), so
both give the bits of the cpp port. fromBits32 is the wrap of the int of
32 bits of the cpp port, for the hosts whose long has 64 bits.
*/
class FixedPoint
{
  private:
    static long abs32(fixed_t value);

  public:
    static fixed_t fixedMul(fixed_t a, fixed_t b);

    /**
    INT_MIN or INT_MAX, with the sign of the quotient, when it does not fit
    */
    static fixed_t fixedDiv(fixed_t a, fixed_t b);

    /**
    The number of 32 bits, in two's complement, of the lowest 32 bits of `bits`
    */
    static fixed_t fromBits32(unsigned long bits);
};

#endif
