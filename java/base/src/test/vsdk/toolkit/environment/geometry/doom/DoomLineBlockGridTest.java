package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class DoomLineBlockGridTest
{
    @Test
    void headerAndLists()
    {
        // Arrange: 2 x 1 blocks at (-64, 32); both blocks share the list at word 6
        ArrayList<Short> words = new ArrayList<Short>();
        final short[] lump = { -64, 32, 2, 1, 6, 6, 0, 12, 13, -1 };
        for ( int i = 0; i < 10; i++ ) {
            words.add(lump[i]);
        }
        final DoomLineBlockGrid blockMap = new DoomLineBlockGrid(words);

        // Assert
        expectTrue(blockMap.hasHeader());
        expectEq(blockMap.getOrigin(), new Vector2Di(-64, 32));
        expectEq(blockMap.getColumns(), 2);
        expectEq(blockMap.getRows(), 1);
        expectEq(blockMap.getListOffset(0, 0), 6);
        expectEq(blockMap.getListOffset(1, 0), 6);
        expectEq(blockMap.getWords().get(7), 12);
        expectEq(blockMap.getWords().get(9), DoomLineBlockGrid.LIST_END);
    }

    @Test
    void emptyLumpHasNoHeader()
    {
        // Assert
        expectFalse(new DoomLineBlockGrid().hasHeader());
        expectEq(new DoomLineBlockGrid().getBlockCount(), 0);
        expectEq(new DoomLineBlockGrid().getListStarts().size(), 0);
    }

    private static DoomLineBlockGrid gridOf(short[] lump)
    {
        ArrayList<Short> words = new ArrayList<Short>();
        for ( int i = 0; i < lump.length; i++ ) {
            words.add(lump[i]);
        }
        return new DoomLineBlockGrid(words);
    }

    /**
    2 x 1 blocks at (0, 0): the list of the block 0 at word 6 (its head, the
    lines 0 and 1) and the one of the block 1 at word 10 (its head and the line 1)
    */
    private static DoomLineBlockGrid twoBlocks()
    {
        return gridOf(new short[] { 0, 0, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1, -1 });
    }

    private static ArrayList<Integer> integers(int... values)
    {
        ArrayList<Integer> list = new ArrayList<Integer>();
        for ( int i = 0; i < values.length; i++ ) {
            list.add(values[i]);
        }
        return list;
    }

    @Test
    void given_twoBlocks_when_blocksAsked_then_theirPlacesAndBoxesAreTheGrid()
    {
        // Arrange
        final DoomLineBlockGrid grid = twoBlocks();

        // Assert
        expectEq(grid.getBlockCount(), 2);
        expectEq(grid.getColumnOf(1), 1);
        expectEq(grid.getRowOf(1), 0);
        expectEq(grid.getListOffsetOf(1), 10);
        expectEq(grid.getBlockBounds(1).getMinimum(), new Vector2Di(128, 0));
        expectEq(grid.getBlockBounds(1).getMaximum(), new Vector2Di(256, 128));
        expectEq(grid.getBounds().getMinimum(), new Vector2Di(0, 0));
        expectEq(grid.getBounds().getMaximum(), new Vector2Di(256, 128));
    }

    @Test
    void given_twoBlocks_when_listsAsked_then_eachOneEndsAtItsEnd()
    {
        // Arrange
        final DoomLineBlockGrid grid = twoBlocks();

        // Assert
        expectEq(grid.getListStarts(), integers(6, 10));
        expectEq(grid.getListWords(6), integers(0, 0, 1));
        expectEq(grid.getLines(0), integers(0, 1));
        expectEq(grid.getLines(1), integers(1));
        expectEq(grid.getBlocksOfList(0), integers(0));
        expectEq(grid.getBlocksOfList(1), integers(1));
        expectEq(grid.getBlocksOfList(2), integers());
        expectEq(grid.getLinesOf(integers(0, 1)), integers(0, 1));
    }

    @Test
    void given_twoBlocks_when_listOfAWordAsked_then_itIsTheListThatHoldsIt()
    {
        // Arrange
        final DoomLineBlockGrid grid = twoBlocks();

        // Assert
        expectEq(grid.getListIndexOf(6), 0);
        expectEq(grid.getListIndexOf(9), 0);
        expectEq(grid.getListIndexOf(11), 1);
        expectEq(grid.getListIndexOf(5), -1);
        expectEq(grid.getListIndexOf(13), -1);
    }

    @Test
    void given_sharedList_when_blocksOfItAsked_then_bothPointToIt()
    {
        // Arrange
        final DoomLineBlockGrid grid = gridOf(new short[] { -64, 32, 2, 1, 6, 6, 0, 12, 13, -1 });

        // Assert
        expectEq(grid.getBlocksOfList(0), integers(0, 1));
        expectEq(grid.getLines(1), integers(12, 13));
    }

    @Test
    void given_truncatedLumps_when_read_then_onlyWhatTheyHoldIsUsed()
    {
        // Arrange: 2 x 2 blocks with one offset; one list without its end
        final DoomLineBlockGrid oneOffset = gridOf(new short[] { 0, 0, 2, 2, 5 });
        final DoomLineBlockGrid noEnd = gridOf(new short[] { 0, 0, 1, 1, 5, 0, 3 });

        // Assert
        expectEq(oneOffset.getBlockCount(), 1);
        expectEq(oneOffset.getListStarts().size(), 0);
        expectEq(noEnd.getListStarts(), integers(5));
        expectEq(noEnd.getLines(0), integers(3));
    }
}
