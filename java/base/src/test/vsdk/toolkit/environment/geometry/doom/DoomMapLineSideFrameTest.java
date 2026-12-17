package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The two edges of the line between the two rooms of DoomMapTest: it goes up from the vertex 1 to the vertex 4, with the
right room (sector 1) in front and the left one (sector 0) behind.
*/
class DoomMapLineSideFrameTest
{
    @Test
    void given_lineBetweenTwoSectors_when_framesMade_then_twoOppositeEdgesWithTheHeightsOfTheirSectors()
    {
        // Action
        ArrayList<DoomMapLineSideFrame> frames = DoomMapLineSideFrame.framesOf(DoomMapTest.twoRooms());

        // Assert
        DoomMapLineSideFrame front = frames.get(0);
        DoomMapLineSideFrame back = frames.get(1);
        assertThat(frames).hasSize(2);
        assertThat(front.getLineSide()).isZero();
        assertThat(front.getSector()).isEqualTo(1);
        assertThat(front.getFrame().getIndex()).isZero();
        assertThat(front.getFrame().getStart().getIndex()).isEqualTo(1);
        assertThat(front.getFrame().getEnd().getIndex()).isEqualTo(4);
        assertThat(front.getFrame().getHeightCount()).isEqualTo(2);
        assertThat(front.getFrame().getHeight(0)).isEqualTo(-16);
        assertThat(front.getFrame().getHeight(1)).isEqualTo(96);
        assertThat(back.getLineSide()).isEqualTo(1);
        assertThat(back.getSector()).isZero();
        assertThat(back.getFrame().getIndex()).isZero();
        assertThat(back.getFrame().getStart().getIndex()).isEqualTo(4);
        assertThat(back.getFrame().getEnd().getIndex()).isEqualTo(1);
        assertThat(back.getFrame().getHeight(0)).isEqualTo(0);
        assertThat(back.getFrame().getHeight(1)).isEqualTo(128);
    }

    @Test
    void given_lineSegments_when_framesMade_then_edgesBetweenTheirVerticesWithTheSideAndTheSectorOfTheirLine()
    {
        // Arrange
        DoomMap split = DoomBspLeafTestFixtures.splitLines();

        // Action
        ArrayList<DoomMapLineSideFrame> frames = DoomMapLineSideFrame.framesOfLineSegments(split);
        DoomMapLineSideFrame back = DoomMapLineSideFrame.ofLineSegment(DoomMapTest.twoRooms(), 1);

        // Assert: the seg 0 is the right half of the line 0; the seg 1 of the two rooms runs along the back side
        assertThat(frames).hasSize(6);
        assertThat(frames.get(0).getLineSide()).isZero();
        assertThat(frames.get(0).getSector()).isZero();
        assertThat(frames.get(0).getFrame().getIndex()).isZero();
        assertThat(frames.get(0).getFrame().getStart().getIndex()).isEqualTo(4);
        assertThat(frames.get(0).getFrame().getEnd().getIndex()).isEqualTo(3);
        assertThat(frames.get(0).getFrame().getHeight(0)).isEqualTo(0);
        assertThat(frames.get(0).getFrame().getHeight(1)).isEqualTo(128);
        assertThat(frames.get(3).getFrame().getIndex()).isEqualTo(2);
        assertThat(back.getLineSide()).isEqualTo(1);
        assertThat(back.getSector()).isZero();
        assertThat(back.getFrame().getStart().getIndex()).isEqualTo(4);
        assertThat(back.getFrame().getEnd().getIndex()).isEqualTo(1);
    }

    @Test
    void given_sideSharedByTwoLinesAndLineWithoutSides_when_framesMade_then_anEdgeInEachLineThatHasIt()
    {
        // Arrange
        final int none = DoomLineSideIndex.NO_SIDE.getIndex();
        DoomMap map = DoomMapTest.twoRooms();
        map.getLines().add(new DoomLine(0, 5, 0, 0, 0, none, none));
        map.getLines().add(new DoomLine(5, 4, 0, 0, 0, 1, none));

        // Action
        ArrayList<DoomMapLineSideFrame> frames = DoomMapLineSideFrame.framesOf(map);

        // Assert
        assertThat(frames).hasSize(3);
        assertThat(frames.get(2).getLineSide()).isEqualTo(1);
        assertThat(frames.get(2).getFrame().getIndex()).isEqualTo(2);
        assertThat(frames.get(2).getFrame().getStart().getIndex()).isEqualTo(5);
    }
}
