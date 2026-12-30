package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static org.assertj.core.api.Assertions.assertThat;

/**
The frame of the line between the two rooms of DoomMapTest: the left one goes from 0 to 128 and the right one from -16
to 96.
*/
class DoomMapLineFrameTest
{
    @Test
    void given_lineBetweenTwoSectors_when_framesMade_then_heightsOfBothInOrder()
    {
        // Action
        ArrayList<DoomMapLineFrame> frames = DoomMapLineFrame.framesOf(DoomMapTest.twoRooms());

        // Assert
        DoomMapLineFrame frame = frames.get(0);
        assertThat(frames).hasSize(1);
        assertThat(frame.getIndex()).isZero();
        assertThat(frame.getStart().getIndex()).isEqualTo(1);
        assertThat(frame.getStart().getPosition()).isEqualTo(new Vector2Di(64, 0));
        assertThat(frame.getEnd().getIndex()).isEqualTo(4);
        assertThat(frame.getEnd().getPosition()).isEqualTo(new Vector2Di(64, 128));
        assertThat(frame.getHeightCount()).isEqualTo(4);
        assertThat(frame.getHeight(0)).isEqualTo(-16);
        assertThat(frame.getHeight(1)).isEqualTo(0);
        assertThat(frame.getHeight(2)).isEqualTo(96);
        assertThat(frame.getHeight(3)).isEqualTo(128);
    }

    @Test
    void given_lineWithoutSides_when_framesMade_then_atTheHeightZero()
    {
        // Arrange
        DoomMap map = DoomMapTest.twoRooms();
        map.getLines().add(new DoomLine(0, 5, 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex(),
            DoomLineSideIndex.NO_SIDE.getIndex()));

        // Action
        DoomMapLineFrame frame = DoomMapLineFrame.framesOf(map).get(1);

        // Assert
        assertThat(frame.getHeightCount()).isEqualTo(1);
        assertThat(frame.getHeight(0)).isZero();
    }
}
