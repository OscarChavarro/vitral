#ifndef __VSDK_LOOK_UP_TABLE_TRIGONOMETRIC_DEFS__
#define __VSDK_LOOK_UP_TABLE_TRIGONOMETRIC_DEFS__

#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"

// The binary angles (Binary Angle Measurement, BAM): an unsigned number of 32 bits
// is a full turn, and its FINEANGLES fine angles index the lookup tables
constexpr int FINEANGLES = 8192;
constexpr int FINEMASK = (FINEANGLES - 1);


// 0x100000000 to 0x2000
constexpr int ANGLETOFINESHIFT = 19;


// Binary Angle Measument, BAM.

constexpr int ANG45 = 0x20000000;
constexpr int ANG90 = 0x40000000;
constexpr unsigned int ANG180 = 0x80000000;
constexpr unsigned int ANG270 = 0xc0000000;
constexpr unsigned int ANG_MAX = 0xffffffff;

constexpr int ANG1 = (ANG45 / 45);
constexpr unsigned int ANG60 = (ANG180 / 3);

// Heretic code uses this definition as though it represents one
// degree, but it is not!  This is actually ~1.40 degrees.

constexpr int ANG1_X = 0x01000000;

constexpr int SLOPERANGE = 2048;
constexpr int SLOPEBITS = 11;
#define DBITS (FRACBITS - SLOPEBITS)

typedef unsigned int angle_t;


#endif
