package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The cells of the REJECT matrix of the two rooms of DoomMapTest: the sector 0 is the left room (from x = 0 to 64, floor
0, ceiling 128) and the sector 1 the right room (from x = 64 to 128, floor -16, ceiling 96).
*/
class DoomSectorReachPairTest
{
    private static final double EPS = 1.0e-9;

    /**
    The two rooms with another REJECT lump
    */
    private static DoomMap twoRoomsWithReject(ArrayList<Integer> bytes)
    {
        final DoomMap rooms = DoomMapTest.twoRooms();
        return new DoomMap(rooms.getName(), rooms.getSkyBackground(), rooms.getVertices(), rooms.getSectors(),
            rooms.getLineSides(), rooms.getLines(), rooms.getLineSegments(), rooms.getLeaves(), rooms.getNodes(),
            rooms.getLineBlockGrid(), new DoomSectorReachRejectionTable(2, bytes));
    }

    @Test
    void given_twoRooms_when_pairMade_then_itsCentersAreThoseOfTheAreasOfTheRooms()
    {
        // Arrange
        final DoomMap map = DoomMapTest.twoRooms();

        // Action
        final DoomSectorReachPair pair = new DoomSectorReachPair(map, 0, 1);

        // Assert
        assertThat(pair.getFrom()).isEqualTo(0);
        assertThat(pair.getTo()).isEqualTo(1);
        assertThat(pair.getFromCenter().x()).isCloseTo(32.0, offset(EPS));
        assertThat(pair.getFromCenter().y()).isCloseTo(64.0, offset(EPS));
        assertThat(pair.getToCenter().x()).isCloseTo(96.0, offset(EPS));
        assertThat(pair.getToCenter().y()).isCloseTo(64.0, offset(EPS));
    }

    @Test
    void given_twoRooms_when_sightLineMade_then_itGoesFromTheMiddleOfOneRoomToTheOther()
    {
        // Arrange
        final DoomSectorReachPair pair = new DoomSectorReachPair(DoomMapTest.twoRooms(), 0, 1);

        // Action
        final DoomMapLineFrame line = pair.getSightLine();

        // Assert: each end has the number of its sector and the middle height of its room
        assertThat(line.getHeightCount()).isEqualTo(1);
        assertThat(line.getStart().getIndex()).isEqualTo(0);
        assertThat(line.getStart().getPosition().x()).isEqualTo(32);
        assertThat(line.getStart().getHeight(0)).isEqualTo(64);
        assertThat(line.getEnd().getIndex()).isEqualTo(1);
        assertThat(line.getEnd().getPosition().x()).isEqualTo(96);
        assertThat(line.getEnd().getHeight(0)).isEqualTo(40);
    }

    @Test
    void given_oneBitSet_when_pairsMade_then_onlyThatDirectionIsRejected()
    {
        // Arrange: the bit 1 is the pair (0, 1), the bit 2 the pair (1, 0)
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(0x02);
        final DoomMap map = twoRoomsWithReject(bytes);

        // Action
        final DoomSectorReachPair there = new DoomSectorReachPair(map, 0, 1);
        final DoomSectorReachPair back = new DoomSectorReachPair(map, 1, 0);

        // Assert
        assertThat(there.isCovered()).isTrue();
        assertThat(there.isRejected()).isTrue();
        assertThat(back.isCovered()).isTrue();
        assertThat(back.isRejected()).isFalse();
    }

    @Test
    void given_emptyLump_when_pairMade_then_itHasNoBit()
    {
        // Arrange
        final DoomMap map = twoRoomsWithReject(new ArrayList<Integer>());

        // Action
        final DoomSectorReachPair pair = new DoomSectorReachPair(map, 1, 0);

        // Assert
        assertThat(pair.isCovered()).isFalse();
        assertThat(pair.isRejected()).isFalse();
    }

    @Test
    void given_twoRooms_when_pairsChecked_then_onlyTwoDifferentSectorsOfTheMapAreValid()
    {
        // Arrange
        final DoomMap map = DoomMapTest.twoRooms();

        // Action and assert
        assertThat(DoomSectorReachPair.isValid(map, 0, 1)).isTrue();
        assertThat(DoomSectorReachPair.isValid(map, 1, 0)).isTrue();
        assertThat(DoomSectorReachPair.isValid(map, 1, 1)).isFalse();
        assertThat(DoomSectorReachPair.isValid(map, 0, 2)).isFalse();
        assertThat(DoomSectorReachPair.isValid(map, -1, 0)).isFalse();
    }

    /** Without the areas of the BSP tree, the center is the one of the ends of the lines of the sector */
    @Test
    void given_aMapWithoutLeaves_when_pairMade_then_itsCentersAreThoseOfItsLines()
    {
        // Arrange
        final DoomMap rooms = DoomMapTest.twoRooms();
        final DoomMap map = new DoomMap(rooms.getName(), rooms.getSkyBackground(), rooms.getVertices(),
            rooms.getSectors(), rooms.getLineSides(), rooms.getLines(), new ArrayList<DoomBspLineSegment>(),
            new ArrayList<DoomBspLeaf>(), new ArrayList<DoomBspNode>(), rooms.getLineBlockGrid(),
            new DoomSectorReachRejectionTable(2, new ArrayList<Integer>()));

        // Action
        final DoomSectorReachPair pair = new DoomSectorReachPair(map, 0, 1);

        // Assert: the only line goes from (64, 0) to (64, 128)
        assertThat(pair.getFromCenter().x()).isCloseTo(64.0, offset(EPS));
        assertThat(pair.getFromCenter().y()).isCloseTo(64.0, offset(EPS));
        assertThat(pair.getToCenter().x()).isCloseTo(64.0, offset(EPS));
        assertThat(pair.getToCenter().y()).isCloseTo(64.0, offset(EPS));
    }
}
