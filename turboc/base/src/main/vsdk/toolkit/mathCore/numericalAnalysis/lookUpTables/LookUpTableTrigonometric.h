#ifndef __VSDK_LUT_TRIGONOMETRIC__
#define __VSDK_LUT_TRIGONOMETRIC__

#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.h"

/**
The trigonometric functions of the binary angles of LookUpTableTrigonometricDefs.h,
in fixed point, as lookup tables (those of the Doom engine), in the order of appearance:
 finesine[10240]   - Sine lookup; serves as cosine too (finecosine
                     is a PI/2 phase shift into the same data).
 finetangent[4096] - Tangent LUT; works with BAM (12 of 16 bits,
                     effectively, by shifting).
 tantoangle[2049]  - ArcTan LUT, maps tan(angle) to angle fast.
*/
class LookUpTableTrigonometric
{
  private:
    // Re-use data, is just PI/2 phase shift.
    /// BORROW: place inside the static table `finesine`; never deleted.
    static const fixed_t *const finecosine;

  public:
    // C++ port note: the three tables, as long numbers, take 64 KB: under
    // the large memory model of Turbo C++ 3.0 (DOS), whose data segments
    // have 64 KB, they may need to be compiled as far data (huge model or
    // -zE/-zF options); they are not split, to keep the tables as in the
    // cpp port
    // Effective size is 10240.
    static const fixed_t finesine[5L * LookUpTableTrigonometricDefs::FINEANGLES / 4];

    // Effective size is 4096.
    static const fixed_t finetangent[LookUpTableTrigonometricDefs::FINEANGLES / 2];


    // Effective size is 2049;
    // The +1 size is to handle the case when x==y
    //  without additional checking.
    static const angle_t tantoangle[LookUpTableTrigonometricDefs::SLOPERANGE + 1];

    /**
    Utility function,
     called by R_PointToAngle.
    */
    static long slopeDiv(unsigned long num, unsigned long den);

    /// BORROW (return): place inside a static table; never deleted by the caller.
    static const fixed_t *getFinecosine();

    static fixed_t finecosineUpToFineangles(unsigned long an);
};

inline const fixed_t *LookUpTableTrigonometric::getFinecosine()
{
    return finecosine;
}

/**
The cosine of a fine angle from 0 to FINEANGLES, this one included:
Strife makes FINEANGLES from a random number of 255, and the original
program then read past the table of the sines the first number of
tantoangle, 0.  Reading past the table would give what the linker puts
there.
*/
inline fixed_t LookUpTableTrigonometric::finecosineUpToFineangles(unsigned long an)
{
    return an < LookUpTableTrigonometricDefs::FINEANGLES ? finecosine[an] : 0;
}

#endif
