#ifndef __DOOM_LINE__
#define __DOOM_LINE__

/**
A record of the LINEDEFS lump of Doom, Heretic and Strife: a wall between
two vertices, with a side towards each sector it separates. The flags, the
special and the tag are kept as numbers; each game gives them a meaning.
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
    // The side number of a line without that side
    enum { NO_SIDE = -1 };
    // Flags of a line: it blocks the moves, it blocks the moves of the
    // monsters, it has two sides, its upper texture hangs from the ceiling of
    // its front sector, its lower texture (or its middle texture) is placed
    // from the bottom, and the automap shows it as a wall of one side (the
    // secret doors, ML_SECRET)
    enum { BLOCKS = 1 };
    enum { BLOCKS_MONSTERS = 2 };
    enum { TWO_SIDED = 4 };
    enum { UPPER_TEXTURE_UNPEGGED = 8 };
    enum { LOWER_TEXTURE_UNPEGGED = 16 };
    enum { SECRET = 32 };

    DoomLine();

    DoomLine(long inStartVertex, long inEndVertex, long inFlags, long inSpecial, long inTag, long inFrontSide,
             long inBackSide);

    long getStartVertex() const;
    long getEndVertex() const;
    long getFlags() const;
    long getSpecial() const;
    long getTag() const;
    long getFrontSide() const;
    long getBackSide() const;
    long getSide(long side) const;
};

inline DoomLine::DoomLine()
    : startVertex(), endVertex(), flags(), special(), tag(), frontSide(NO_SIDE), backSide(NO_SIDE)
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

inline long DoomLine::getSpecial() const
{
    return special;
}

inline long DoomLine::getTag() const
{
    return tag;
}

/**
Indices in DoomMap::getLineSides(), or NO_SIDE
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

#endif
