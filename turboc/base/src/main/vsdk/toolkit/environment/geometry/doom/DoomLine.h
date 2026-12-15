#ifndef __DOOM_LINE__
#define __DOOM_LINE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineFlag.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.h"

/**
A record of the LINEDEFS lump of Doom, Heretic and Strife: a wall between
two vertices, with a side towards each sector it separates. The flags, the
special and the tag are kept as numbers; each game gives them a meaning. The
flags that the engine uses are those of DoomLineFlag.
*/
class DoomLine
{
  private:
    long startVertex;
    long endVertex;
    long flags;
    long special;
    long tag;
    long frontSide;
    long backSide;

  public:
    DoomLine();

    DoomLine(long inStartVertex, long inEndVertex, long inFlags, long inSpecial, long inTag, long inFrontSide,
             long inBackSide);

    long getStartVertex() const;
    long getEndVertex() const;
    long getFlags() const;
    BOOLEAN hasFlag(const DoomLineFlag &flag) const;
    long getSpecial() const;
    long getTag() const;
    long getFrontSide() const;
    long getBackSide() const;
    long getSide(long side) const;
    BOOLEAN hasFrontSide() const;
    BOOLEAN hasBackSide() const;
    BOOLEAN hasSide(long side) const;
};

inline DoomLine::DoomLine()
    : startVertex(), endVertex(), flags(), special(), tag(), frontSide(DoomLineSideIndex::NO_SIDE),
      backSide(DoomLineSideIndex::NO_SIDE)
{
}

inline DoomLine::DoomLine(long inStartVertex, long inEndVertex, long inFlags, long inSpecial, long inTag,
                          long inFrontSide, long inBackSide)
    : startVertex(inStartVertex), endVertex(inEndVertex), flags(inFlags), special(inSpecial), tag(inTag),
      frontSide(inFrontSide), backSide(inBackSide)
{
}

/**
Indices in DoomMap::getVertices()
*/
inline long DoomLine::getStartVertex() const
{
    return startVertex;
}

inline long DoomLine::getEndVertex() const
{
    return endVertex;
}

inline long DoomLine::getFlags() const
{
    return flags;
}

inline BOOLEAN DoomLine::hasFlag(const DoomLineFlag &flag) const
{
    return flag.isIn(flags);
}

inline long DoomLine::getSpecial() const
{
    return special;
}

inline long DoomLine::getTag() const
{
    return tag;
}

/**
Indices in DoomMap::getLineSides(), or DoomLineSideIndex::NO_SIDE
*/
inline long DoomLine::getFrontSide() const
{
    return frontSide;
}

inline long DoomLine::getBackSide() const
{
    return backSide;
}

/**
The front side (0) or the back side (1)
*/
inline long DoomLine::getSide(long side) const
{
    return side == 0 ? frontSide : backSide;
}

inline BOOLEAN DoomLine::hasFrontSide() const
{
    return frontSide != DoomLineSideIndex::NO_SIDE;
}

inline BOOLEAN DoomLine::hasBackSide() const
{
    return backSide != DoomLineSideIndex::NO_SIDE;
}

/**
Whether it has its front side (0) or its back side (1)
*/
inline BOOLEAN DoomLine::hasSide(long side) const
{
    return side == 0 ? hasFrontSide() : hasBackSide();
}

#endif
