#ifndef __DOOM_LINE_BLOCK_GRID__
#define __DOOM_LINE_BLOCK_GRID__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
The BLOCKMAP lump: a grid of square blocks of 128 map units over the map,
with the list of the lines that cross each block.

The lump is kept as its 16 bit words, as written: a header (origin x and y,
columns, rows), the offset of the list of each block, and the lists. Each
list starts with 0 and ends with -1. Lists may be shared by several blocks,
so the words are kept instead of a list per block.
*/
class DoomLineBlockGrid
{
  private:
    java::ArrayList<short> words;

  public:
    static constexpr int HEADER_WORDS = 4;
    static constexpr int BLOCK_SIZE = 128;
    static constexpr int LIST_END = -1;

    DoomLineBlockGrid();

    explicit DoomLineBlockGrid(const java::ArrayList<short> &inWords);

    const java::ArrayList<short> &getWords() const;
    bool hasHeader() const;
    Vector2Di getOrigin() const;
    int getColumns() const;
    int getRows() const;
    int getListOffset(int column, int row) const;
};

inline DoomLineBlockGrid::DoomLineBlockGrid()
    : words()
{
}

inline DoomLineBlockGrid::DoomLineBlockGrid(const java::ArrayList<short> &inWords)
    : words(inWords)
{
}

inline const java::ArrayList<short> &DoomLineBlockGrid::getWords() const
{
    return words;
}

/**
False for an empty or truncated lump, which has no header
*/
inline bool DoomLineBlockGrid::hasHeader() const
{
    return words.size() >= HEADER_WORDS;
}

inline Vector2Di DoomLineBlockGrid::getOrigin() const
{
    return Vector2Di(words.get(0), words.get(1));
}

inline int DoomLineBlockGrid::getColumns() const
{
    return words.get(2);
}

inline int DoomLineBlockGrid::getRows() const
{
    return words.get(3);
}

/**
The offset, in words from the start of the lump, of the list of a block
*/
inline int DoomLineBlockGrid::getListOffset(int column, int row) const
{
    return words.get(HEADER_WORDS + row * getColumns() + column);
}

#endif
