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
    int startVertex;
    int endVertex;
    int flags;
    int special;
    int tag;
    int frontSide;
    int backSide;

  public:
    // The side number of a line without that side
    static constexpr int NO_SIDE = -1;
    // Flags of a line: it blocks the moves, it blocks the moves of the
    // monsters, it has two sides, its upper texture hangs from the ceiling of
    // its front sector, its lower texture (or its middle texture) is placed
    // from the bottom, and the automap shows it as a wall of one side (the
    // secret doors, ML_SECRET)
    static constexpr int BLOCKS = 1;
    static constexpr int BLOCKS_MONSTERS = 2;
    static constexpr int TWO_SIDED = 4;
    static constexpr int UPPER_TEXTURE_UNPEGGED = 8;
    static constexpr int LOWER_TEXTURE_UNPEGGED = 16;
    static constexpr int SECRET = 32;

    DoomLine();

    DoomLine(int inStartVertex, int inEndVertex, int inFlags, int inSpecial, int inTag, int inFrontSide,
             int inBackSide);

    int getStartVertex() const;
    int getEndVertex() const;
    int getFlags() const;
    int getSpecial() const;
    int getTag() const;
    int getFrontSide() const;
    int getBackSide() const;
    int getSide(int side) const;
};

inline DoomLine::DoomLine()
    : startVertex(), endVertex(), flags(), special(), tag(), frontSide(NO_SIDE), backSide(NO_SIDE)
{
}

inline DoomLine::DoomLine(int inStartVertex, int inEndVertex, int inFlags, int inSpecial, int inTag,
                          int inFrontSide, int inBackSide)
    : startVertex(inStartVertex), endVertex(inEndVertex), flags(inFlags), special(inSpecial), tag(inTag),
      frontSide(inFrontSide), backSide(inBackSide)
{
}

/**
Indices in DoomMap::getVertices()
*/
inline int DoomLine::getStartVertex() const
{
    return startVertex;
}

inline int DoomLine::getEndVertex() const
{
    return endVertex;
}

inline int DoomLine::getFlags() const
{
    return flags;
}

inline int DoomLine::getSpecial() const
{
    return special;
}

inline int DoomLine::getTag() const
{
    return tag;
}

/**
Indices in DoomMap::getLineSides(), or NO_SIDE
*/
inline int DoomLine::getFrontSide() const
{
    return frontSide;
}

inline int DoomLine::getBackSide() const
{
    return backSide;
}

/**
The front side (0) or the back side (1)
*/
inline int DoomLine::getSide(int side) const
{
    return side == 0 ? frontSide : backSide;
}

#endif
