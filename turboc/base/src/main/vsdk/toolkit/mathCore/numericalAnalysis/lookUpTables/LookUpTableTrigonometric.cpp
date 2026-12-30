#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"

// to get a global angle from cartesian coordinates, the coordinates are
// flipped until they are in the first octant of the coordinate system, then
// the y (<=x) is scaled and divided by x to get a tangent (slope) value
// which is looked up in the tantoangle[] table.  The +1 size is to handle
// the case when x==y without additional checking.

long LookUpTableTrigonometric::slopeDiv(unsigned long num, unsigned long den)
{
    unsigned long ans;

    if (den < 512)
    {
        return LookUpTableTrigonometricDefs::SLOPERANGE;
    }
    else
    {
        // C++ port note: the shift wraps in 32 bits, as the one of the
        // unsigned int of the cpp port
        ans = ((num << 3) & 0xFFFFFFFFUL) / (den >> 8);

        if (ans <= LookUpTableTrigonometricDefs::SLOPERANGE)
        {
            return (long)ans;
        }
        else
        {
            return LookUpTableTrigonometricDefs::SLOPERANGE;
        }
    }
}

const fixed_t LookUpTableTrigonometric::finetangent[4096] = {
#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/tables/finetangent.h"
};


const fixed_t LookUpTableTrigonometric::finesine[10240] = {
#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/tables/finesine.h"
};

const fixed_t *const LookUpTableTrigonometric::finecosine = &finesine[LookUpTableTrigonometricDefs::FINEANGLES / 4];

const angle_t LookUpTableTrigonometric::tantoangle[2049] = {
#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/tables/tantoangle.h"
};

const long LookUpTableTrigonometricDefs::ANG45 = 0x20000000L;
const long LookUpTableTrigonometricDefs::ANG90 = 0x40000000L;
const unsigned long LookUpTableTrigonometricDefs::ANG180 = 0x80000000UL;
const unsigned long LookUpTableTrigonometricDefs::ANG270 = 0xc0000000UL;
const unsigned long LookUpTableTrigonometricDefs::ANG_MAX = 0xffffffffUL;
const long LookUpTableTrigonometricDefs::ANG1 = (0x20000000L / 45);
const unsigned long LookUpTableTrigonometricDefs::ANG60 = (0x80000000UL / 3);
const long LookUpTableTrigonometricDefs::ANG1_X = 0x01000000L;
