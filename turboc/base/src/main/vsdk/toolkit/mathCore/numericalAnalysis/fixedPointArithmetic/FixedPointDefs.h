#ifndef __VSDK_FIXED_POINT_DEFS__
#define __VSDK_FIXED_POINT_DEFS__

/**
Fixed point numbers of 32 bits, as 16.16 (16 bits of integer part and 16 of
fraction), as the Doom engine uses them

C++ port note: the int of 32 bits of the cpp port is a long here (the int
of Turbo C++ 3.0 has 16 bits). Where long has 64 bits (LP64 hosts) the
numbers are kept in the range of 32 bits by the code that would wrap in
the cpp port (FixedPoint::fromBits32). A constant that fits the 16 bits of
an enum is one; the others are static members defined in FixedPoint.cpp,
so a static initializer of another file builds them from the enums.
*/
class FixedPointDefs
{
  public:
    enum { FRACBITS = 16 };
    static const long FRACUNIT;
};

typedef long fixed_t;

#endif
