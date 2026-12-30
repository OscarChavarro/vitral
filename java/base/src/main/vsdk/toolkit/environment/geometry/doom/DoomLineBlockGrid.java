package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;
import java.util.TreeSet;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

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
*/
public class DoomLineBlockGrid
{
    public static final int HEADER_WORDS = 4;
    public static final int BLOCK_SIZE = 128;
    public static final int LIST_START = 0;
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

    /**
    The blocks that have an offset: columns x rows, or fewer when the lump is
    shorter, and none without a header
    */
    public int getBlockCount()
    {
        if ( !hasHeader() ) {
            return 0;
        }
        final int blocks = Math.max(0, getColumns()) * Math.max(0, getRows());
        return Math.min(blocks, words.size() - HEADER_WORDS);
    }

    /**
    @param block the index of a block, row after row from the lower left one
    */
    public int getColumnOf(int block)
    {
        return block % getColumns();
    }

    public int getRowOf(int block)
    {
        return block / getColumns();
    }

    /**
    The offset, in words from the start of the lump, of the list of a block
    */
    public int getListOffsetOf(int block)
    {
        return words.get(HEADER_WORDS + block);
    }

    /**
    The square of a block, in map units
    */
    public Bounds2Di getBlockBounds(int block)
    {
        final int x = getOrigin().x() + getColumnOf(block) * BLOCK_SIZE;
        final int y = getOrigin().y() + getRowOf(block) * BLOCK_SIZE;
        return new Bounds2Di(new Vector2Di(x, y), new Vector2Di(x + BLOCK_SIZE, y + BLOCK_SIZE));
    }

    /**
    The box of the whole grid, in map units: from the origin to the upper
    right corner of the last block
    */
    public Bounds2Di getBounds()
    {
        final Vector2Di origin = getOrigin();
        return new Bounds2Di(origin, new Vector2Di(origin.x() + Math.max(0, getColumns()) * BLOCK_SIZE,
            origin.y() + Math.max(0, getRows()) * BLOCK_SIZE));
    }

    /**
    The first word of each list, in the order of the lump: the lists start
    after the offsets and each one ends with LIST_END, but the last one may
    end with the lump
    */
    public ArrayList<Integer> getListStarts()
    {
        ArrayList<Integer> starts = new ArrayList<Integer>();
        if ( !hasHeader() ) {
            return starts;
        }
        boolean starting = true;
        for ( int k = HEADER_WORDS + getBlockCount(); k < words.size(); k++ ) {
            if ( starting ) {
                starts.add(k);
            }
            starting = words.get(k) == LIST_END;
        }
        return starts;
    }

    /**
    The words of a list as the engine reads them, from an offset up to
    LIST_END, without it, as numbers of lines from 0 to 65535; none for an
    offset out of the lump
    */
    public ArrayList<Integer> getListWords(int offset)
    {
        ArrayList<Integer> lines = new ArrayList<Integer>();
        if ( offset < 0 ) {
            return lines;
        }
        for ( int k = offset; k < words.size() && words.get(k) != LIST_END; k++ ) {
            lines.add(words.get(k) & 0xFFFF);
        }
        return lines;
    }

    /**
    The lines of a block: the words of its list, without the LIST_START at
    its head
    */
    public ArrayList<Integer> getLines(int block)
    {
        ArrayList<Integer> lines = getListWords(getListOffsetOf(block));
        if ( !lines.isEmpty() && lines.get(0) == LIST_START ) {
            lines.remove(0);
        }
        return lines;
    }

    /**
    The blocks whose offset is a word of a list, from its first word to its
    LIST_END
    @param list the index of the list in getListStarts
    */
    public ArrayList<Integer> getBlocksOfList(int list)
    {
        ArrayList<Integer> blocks = new ArrayList<Integer>();
        final ArrayList<Integer> starts = getListStarts();
        if ( list < 0 || list >= starts.size() ) {
            return blocks;
        }
        final int first = starts.get(list);
        final int last = list + 1 < starts.size() ? starts.get(list + 1) - 1 : words.size() - 1;
        for ( int block = 0; block < getBlockCount(); block++ ) {
            final int offset = getListOffsetOf(block);
            if ( offset >= first && offset <= last ) {
                blocks.add(block);
            }
        }
        return blocks;
    }

    /**
    The index in getListStarts of the list that holds a word of the lump, or
    -1 for a word before the lists or out of the lump
    */
    public int getListIndexOf(int offset)
    {
        final ArrayList<Integer> starts = getListStarts();
        if ( offset >= words.size() ) {
            return -1;
        }
        int list = -1;
        for ( int i = 0; i < starts.size() && starts.get(i) <= offset; i++ ) {
            list = i;
        }
        return list;
    }

    /**
    The lines of some blocks (getLines), each one once, from the lowest
    */
    public ArrayList<Integer> getLinesOf(ArrayList<Integer> blocks)
    {
        TreeSet<Integer> lines = new TreeSet<Integer>();
        for ( int i = 0; i < blocks.size(); i++ ) {
            lines.addAll(getLines(blocks.get(i)));
        }
        return new ArrayList<Integer>(lines);
    }
}
