#ifndef __DOOM_LINE_BLOCK_GRID__
#define __DOOM_LINE_BLOCK_GRID__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"

/**
The BLOCKMAP lump: a grid of square blocks of 128 map units over the map,
with the list of the lines that cross each block.

The lump is kept as its 16 bit words, as written, in three parts:

- the header: the origin x and y (the lower left corner of the grid, in map
  units), and the number of columns and of rows;
- the offsets: one per block, row after row from the lower left one, the
  word of the lump where the list of the block starts;
- the lists: the numbers of the lines that cross a block, each one starting
  with 0 and ending with -1.

Lists may be shared by several blocks, so the words are kept instead of a
list per block. The engine reads every word of a list up to the -1 as a line
(P_BlockLinesIterator), the 0 at its head included, so it checks the line 0
in every block.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid`.
C++ port note: the counts, the indexes and the coordinates of the blocks are
long numbers (Turbo C++ 3.0 has an int of 16 bits, and columns x rows or the
corners of the blocks, in map units, may not fit in it).
*/
class DoomLineBlockGrid
{
  private:
    ArrayList<short> words;

  public:
    enum { HEADER_WORDS = 4 };
    enum { BLOCK_SIZE = 128 };
    enum { LIST_START = 0 };
    enum { LIST_END = -1 };

    DoomLineBlockGrid();

    explicit DoomLineBlockGrid(const ArrayList<short> &inWords);

    const ArrayList<short> &getWords() const;
    BOOLEAN hasHeader() const;
    Vector2Di getOrigin() const;
    long getColumns() const;
    long getRows() const;
    long getListOffset(long column, long row) const;

    /**
    The blocks that have an offset: columns x rows, or fewer when the lump is
    shorter, and none without a header
    */
    long getBlockCount() const;

    /**
    @param block the index of a block, row after row from the lower left one
    */
    long getColumnOf(long block) const;

    long getRowOf(long block) const;

    /**
    The offset, in words from the start of the lump, of the list of a block
    */
    long getListOffsetOf(long block) const;

    /**
    The square of a block, in map units
    */
    Bounds2Di getBlockBounds(long block) const;

    /**
    The box of the whole grid, in map units: from the origin to the upper
    right corner of the last block
    */
    Bounds2Di getBounds() const;

    /**
    The first word of each list, in the order of the lump: the lists start
    after the offsets and each one ends with LIST_END, but the last one may
    end with the lump
    */
    ArrayList<long> getListStarts() const;

    /**
    The words of a list as the engine reads them, from an offset up to
    LIST_END, without it, as numbers of lines from 0 to 65535; none for an
    offset out of the lump
    */
    ArrayList<long> getListWords(long offset) const;

    /**
    The lines of a block: the words of its list, without the LIST_START at
    its head
    */
    ArrayList<long> getLines(long block) const;

    /**
    The blocks whose offset is a word of a list, from its first word to its
    LIST_END
    @param list the index of the list in getListStarts
    */
    ArrayList<long> getBlocksOfList(long list) const;

    /**
    The index in getListStarts of the list that holds a word of the lump, or
    -1 for a word before the lists or out of the lump
    */
    long getListIndexOf(long offset) const;

    /**
    The lines of some blocks (getLines), each one once, from the lowest
    */
    ArrayList<long> getLinesOf(const ArrayList<long> &blocks) const;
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

inline long DoomLineBlockGrid::getColumnOf(long block) const
{
    return block % getColumns();
}

inline long DoomLineBlockGrid::getRowOf(long block) const
{
    return block / getColumns();
}

inline long DoomLineBlockGrid::getListOffsetOf(long block) const
{
    return words.get(HEADER_WORDS + block);
}

#endif
