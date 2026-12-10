package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector2Di;

/**
The BLOCKMAP lump: a grid of square blocks of 128 map units over the map,
with the list of the lines that cross each block.

The lump is kept as its 16 bit words, as written: a header (origin x and y,
columns, rows), the offset of the list of each block, and the lists. Each
list starts with 0 and ends with -1. Lists may be shared by several blocks,
so the words are kept instead of a list per block.
*/
public class DoomLineBlockGrid
{
    public static final int HEADER_WORDS = 4;
    public static final int BLOCK_SIZE = 128;
    public static final int LIST_END = -1;

    private final ArrayList<Short> words;

    public DoomLineBlockGrid()
    {
        this(new ArrayList<Short>());
    }

    public DoomLineBlockGrid(ArrayList<Short> inWords)
    {
        words = new ArrayList<Short>(inWords);
    }

    public ArrayList<Short> getWords()
    {
        return words;
    }

    /**
    False for an empty or truncated lump, which has no header
    */
    public boolean hasHeader()
    {
        return words.size() >= HEADER_WORDS;
    }

    public Vector2Di getOrigin()
    {
        return new Vector2Di(words.get(0), words.get(1));
    }

    public int getColumns()
    {
        return words.get(2);
    }

    public int getRows()
    {
        return words.get(3);
    }

    /**
    The offset, in words from the start of the lump, of the list of a block
    */
    public int getListOffset(int column, int row)
    {
        return words.get(HEADER_WORDS + row * getColumns() + column);
    }
}
