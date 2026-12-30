#ifndef __VSDK_DOOM_WALL__
#define __VSDK_DOOM_WALL__

#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomDirectedLine.h"

/**
A line of a map as the physics of the Doom engine sees it, in fixed point:
its line, its box, its direction (DoomPlanarGeometry::slopeOf), its flags
(DoomLine) and the sectors in front of it and behind it
*/
class DoomWall
{
  public:
    enum { NO_SECTOR = -1 };

  private:
    DoomDirectedLine line;
    Bounds2Di box;
    long slope;
    long flags;
    long frontSector;
    long backSector;

  public:
    // Only used by ArrayList
    DoomWall();
    DoomWall(const DoomDirectedLine &inLine, const Bounds2Di &inBox, long inSlope, long inFlags, long inFrontSector,
             long inBackSector);

    const DoomDirectedLine &getLine() const;
    const Bounds2Di &getBox() const;
    long getSlope() const;
    long getFlags() const;
    long getFrontSector() const;
    long getBackSector() const;
};

inline DoomWall::DoomWall()
    : line(0, 0, 0, 0), box(), slope(0), flags(0), frontSector(NO_SECTOR), backSector(NO_SECTOR)
{
}

inline DoomWall::DoomWall(const DoomDirectedLine &inLine, const Bounds2Di &inBox, long inSlope, long inFlags,
                          long inFrontSector, long inBackSector)
    : line(inLine), box(inBox), slope(inSlope), flags(inFlags), frontSector(inFrontSector), backSector(inBackSector)
{
}

inline const DoomDirectedLine &DoomWall::getLine() const
{
    return line;
}

inline const Bounds2Di &DoomWall::getBox() const
{
    return box;
}

inline long DoomWall::getSlope() const
{
    return slope;
}

inline long DoomWall::getFlags() const
{
    return flags;
}

inline long DoomWall::getFrontSector() const
{
    return frontSector;
}

/**
NO_SECTOR for a one sided line
*/
inline long DoomWall::getBackSector() const
{
    return backSector;
}

#endif
