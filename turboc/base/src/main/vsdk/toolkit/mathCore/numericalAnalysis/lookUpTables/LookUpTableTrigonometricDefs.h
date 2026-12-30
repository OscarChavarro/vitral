#ifndef __VSDK_LUT_TRIGONOMETRIC_DEFS__
#define __VSDK_LUT_TRIGONOMETRIC_DEFS__

#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"

/**
The binary angles (Binary Angle Measurement, BAM): an unsigned number of 32 bits
is a full turn, and its FINEANGLES fine angles index the lookup tables

C++ port note: the unsigned int of 32 bits of the cpp port is an unsigned
long here; the code that would wrap in the cpp port keeps the angles in 32
bits (& 0xFFFFFFFFUL) where long has 64 bits. A constant that fits the 16
bits of an enum is one; the others are static members defined in
LookUpTableTrigonometric.cpp.
*/
class LookUpTableTrigonometricDefs
{
  public:
    enum { FINEANGLES = 8192 };
    enum { FINEMASK = (FINEANGLES - 1) };

    // 0x100000000 to 0x2000
    enum { ANGLETOFINESHIFT = 19 };

    // Binary Angle Measurement, BAM.

    static const long ANG45;
    static const long ANG90;
    static const unsigned long ANG180;
    static const unsigned long ANG270;
    static const unsigned long ANG_MAX;

    static const long ANG1;
    static const unsigned long ANG60;

    // Heretic code uses this definition as though it represents one
    // degree, but it is not!  This is actually ~1.40 degrees.

    static const long ANG1_X;

    enum { SLOPERANGE = 2048 };
    enum { SLOPEBITS = 11 };
    enum { DBITS = (FixedPointDefs::FRACBITS - SLOPEBITS) };
};

typedef unsigned long angle_t;

#endif
