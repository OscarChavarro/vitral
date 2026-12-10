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
    ArrayList<short> words;

  public:
    enum { HEADER_WORDS = 4 };
    enum { BLOCK_SIZE = 128 };
    enum { LIST_END = -1 };

    DoomLineBlockGrid();

    explicit DoomLineBlockGrid(const ArrayList<short> &inWords);

    const ArrayList<short> &getWords() const;
    BOOLEAN hasHeader() const;
    Vector2Di getOrigin() const;
    long getColumns() const;
    long getRows() const;
    long getListOffset(long column, long row) const;
};

inline DoomLineBlockGrid::DoomLineBlockGrid()
    : words()
{
}

inline DoomLineBlockGrid::DoomLineBlockGrid(const ArrayList<short> &inWords)
    : words(inWords)
{
}

inline const ArrayList<short> &DoomLineBlockGrid::getWords() const
{
    return words;
}

/**
False for an empty or truncated lump, which has no header
*/
inline BOOLEAN DoomLineBlockGrid::hasHeader() const
{
    return words.size() >= HEADER_WORDS;
}

inline Vector2Di DoomLineBlockGrid::getOrigin() const
{
    return Vector2Di(words.get(0), words.get(1));
}

inline long DoomLineBlockGrid::getColumns() const
{
    return words.get(2);
}

inline long DoomLineBlockGrid::getRows() const
{
    return words.get(3);
}

/**
The offset, in words from the start of the lump, of the list of a block
*/
inline long DoomLineBlockGrid::getListOffset(long column, long row) const
{
    return words.get(HEADER_WORDS + row * getColumns() + column);
}

#endif
