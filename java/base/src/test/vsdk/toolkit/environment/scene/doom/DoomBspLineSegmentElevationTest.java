package vsdk.toolkit.environment.scene.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomBspLeafTestFixtures;
import vsdk.toolkit.environment.geometry.doom.DoomMap;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomBspLineSegmentElevation, with the line segments of DoomBspLeafTestFixtures.splitLines, whose top
line (0) the node cuts at its middle, and with the two sides of the line of DoomMapSurfacesTest.rooms.
*/
class DoomBspLineSegmentElevationTest
{
    @Test
    void theSpanOfALineSegmentIsItsPartOfTheWallOfItsSide()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitLines();

        // Action
        final DoomBspLineSegmentElevation right = new DoomBspLineSegmentElevation(map, DoomMapSurfacesTest.media(), 0);
        final DoomBspLineSegmentElevation left = new DoomBspLineSegmentElevation(map, DoomMapSurfacesTest.media(), 5);

        // Assert: the wall of the whole side, the half of each seg, and the cut of the node between them
        expectEq(0, right.getLineSegment());
        expectEq(64, right.getOffset());
        expectEq(0, right.getSide().getLineSide());
        expectDoubleEq(128.0, right.getSide().getLength());
        expectDoubleEq(64.0, right.getSpanStart());
        expectDoubleEq(128.0, right.getSpanEnd());
        expectDoubleEq(64.0, right.getSpanLength());
        expectEq(1, right.getCuts().size());
        expectDoubleEq(64.0, right.getCuts().get(0));
        expectDoubleEq(0.0, left.getSpanStart());
        expectDoubleEq(64.0, left.getSpanEnd());
        expectEq(0, left.getOffset());
    }

    @Test
    void aLineSegmentOfTheBackSideStartsAtTheEndOfItsLine()
    {
        // Action
        final DoomBspLineSegmentElevation back = new DoomBspLineSegmentElevation(
            DoomMapSurfacesTest.rooms(0, "-", 0, false), DoomMapSurfacesTest.media(), 1);

        // Assert: the whole side, without cuts, as high as the room of the back side
        expectEq(1, back.getSide().getLineSide());
        expectDoubleEq(0.0, back.getSpanStart());
        expectDoubleEq(128.0, back.getSpanEnd());
        expectDoubleEq(80.0, back.getSide().getHeight());
        expectEq(0, back.getCuts().size());
    }
}
