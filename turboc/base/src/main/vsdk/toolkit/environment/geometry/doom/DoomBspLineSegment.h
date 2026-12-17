#ifndef __DOOM_BSP_LINE_SEGMENT__
#define __DOOM_BSP_LINE_SEGMENT__

/**
A record of the SEGS lump: the part of a line that bounds a leaf of
the BSP. The angle is the binary angle of the direction from the start to
the end vertex, in the 16 bits of the lump (0x4000 is 90 degrees); the
offset is the distance, in map units, from the start of the side of the
line to the start of the line segment.
*/
class DoomBspLineSegment
{
  private:
    long startVertex;
    long endVertex;
    long angle;
    long line;
    long side;
    long offset;

  public:
    // Only used by ArrayList
    DoomBspLineSegment();

    DoomBspLineSegment(long inStartVertex, long inEndVertex, long inAngle, long inLine, long inSide, long inOffset);

    long getStartVertex() const;
    long getEndVertex() const;
    long getAngle() const;
    long getLine() const;
    long getSide() const;
    long getOffset() const;
};

inline DoomBspLineSegment::DoomBspLineSegment()
    : startVertex(), endVertex(), angle(), line(), side(), offset()
{
}

inline DoomBspLineSegment::DoomBspLineSegment(long inStartVertex, long inEndVertex, long inAngle, long inLine,
                                              long inSide, long inOffset)
    : startVertex(inStartVertex), endVertex(inEndVertex), angle(inAngle), line(inLine), side(inSide),
      offset(inOffset)
{
}

/**
Indices in DoomMap::getVertices()
*/
inline long DoomBspLineSegment::getStartVertex() const
{
    return startVertex;
}

inline long DoomBspLineSegment::getEndVertex() const
{
    return endVertex;
}

inline long DoomBspLineSegment::getAngle() const
{
    return angle;
}

/**
Index in DoomMap::getLines()
*/
inline long DoomBspLineSegment::getLine() const
{
    return line;
}

/**
0 when the seg runs along the front side of its line, 1 along the back side
*/
inline long DoomBspLineSegment::getSide() const
{
    return side;
}

inline long DoomBspLineSegment::getOffset() const
{
    return offset;
}

#endif
