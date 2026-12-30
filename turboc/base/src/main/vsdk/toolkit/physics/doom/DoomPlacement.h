#ifndef __VSDK_DOOM_PLACEMENT__
#define __VSDK_DOOM_PLACEMENT__

#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"

/**
What a body finds at a position of a map (P_CheckPosition): whether no
wall stops it there, the highest floor and the lowest ceiling of the
sectors that it touches, and the lowest floor (where it could fall down)
*/
class DoomPlacement
{
  private:
    BOOLEAN free;
    fixed_t floorZ;
    fixed_t ceilingZ;
    fixed_t dropOffZ;

  public:
    DoomPlacement(BOOLEAN inFree, fixed_t inFloorZ, fixed_t inCeilingZ, fixed_t inDropOffZ);

    BOOLEAN isFree() const;
    fixed_t getFloorZ() const;
    fixed_t getCeilingZ() const;
    fixed_t getDropOffZ() const;
};

inline DoomPlacement::DoomPlacement(BOOLEAN inFree, fixed_t inFloorZ, fixed_t inCeilingZ, fixed_t inDropOffZ)
    : free(inFree), floorZ(inFloorZ), ceilingZ(inCeilingZ), dropOffZ(inDropOffZ)
{
}

/**
False when a one sided line or a line that blocks crosses the body
*/
inline BOOLEAN DoomPlacement::isFree() const
{
    return free;
}

inline fixed_t DoomPlacement::getFloorZ() const
{
    return floorZ;
}

inline fixed_t DoomPlacement::getCeilingZ() const
{
    return ceilingZ;
}

inline fixed_t DoomPlacement::getDropOffZ() const
{
    return dropOffZ;
}

#endif
