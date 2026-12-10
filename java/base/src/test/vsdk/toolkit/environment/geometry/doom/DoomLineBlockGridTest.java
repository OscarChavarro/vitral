package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector2Di;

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
    }
}
