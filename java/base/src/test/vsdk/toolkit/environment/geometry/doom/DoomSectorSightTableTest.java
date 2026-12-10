package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class DoomSectorSightTableTest
{
    @Test
    void bitOfEachPair()
    {
        // Arrange: 3 sectors, 9 bits; pairs (0, 1) and (2, 2) rejected
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(0x02);
        bytes.add(0x01);
        final DoomSectorSightTable reject = new DoomSectorSightTable(3, bytes);

        // Assert
        expectEq(reject.getNeededBytes(), 2);
        expectTrue(reject.isSightBlocked(0, 1));
        expectFalse(reject.isSightBlocked(1, 0));
        expectTrue(reject.isSightBlocked(2, 2));
        expectFalse(reject.isSightBlocked(2, 1));
    }

    @Test
    void shortLumpDoesNotCoverEveryPair()
    {
        // Arrange: 3 sectors need 2 bytes; the lump has 1
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(0xff);
        final DoomSectorSightTable reject = new DoomSectorSightTable(3, bytes);

        // Assert
        expectTrue(reject.covers(2, 1));
        expectFalse(reject.covers(2, 2));
    }
}
