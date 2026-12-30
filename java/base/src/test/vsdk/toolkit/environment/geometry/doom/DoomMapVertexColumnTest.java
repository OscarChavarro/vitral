package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static org.assertj.core.api.Assertions.assertThat;

/**
The columns of 3D vertices of the two rooms of DoomMapTest: the left one goes from 0 to 128 and the right one from -16
to 96.
*/
class DoomMapVertexColumnTest
{
    @Test
    void given_vertexBetweenTwoSectors_when_columnsMade_then_heightsOfBothInOrder()
    {
        // Arrange
        DoomMap map = DoomMapTest.twoRooms();

        // Action
        ArrayList<DoomMapVertexColumn> columns = DoomMapVertexColumn.columnsOf(map);

        // Assert
        DoomMapVertexColumn column = columns.get(4);
        assertThat(columns).hasSize(6);
        assertThat(column.getIndex()).isEqualTo(4);
        assertThat(column.getPosition()).isEqualTo(new Vector2Di(64, 128));
        assertThat(column.getHeightCount()).isEqualTo(4);
        assertThat(column.getLowest()).isEqualTo(-16);
        assertThat(column.getHeight(1)).isEqualTo(0);
        assertThat(column.getHeight(2)).isEqualTo(96);
        assertThat(column.getHighest()).isEqualTo(128);
    }

    @Test
    void given_vertexWithoutSegments_when_columnsMade_then_heightsOfItsSector()
    {
        // Arrange
        DoomMap map = DoomMapTest.twoRooms();

        // Action
        DoomMapVertexColumn column = DoomMapVertexColumn.columnsOf(map).get(3);

        // Assert
        assertThat(column.getHeightCount()).isEqualTo(2);
        assertThat(column.getLowest()).isEqualTo(-16);
        assertThat(column.getHighest()).isEqualTo(96);
    }

    @Test
    void given_repeatedHeights_when_made_then_eachHeightOnce()
    {
        // Arrange
        ArrayList<Integer> heights = new ArrayList<Integer>();
        heights.add(72);
        heights.add(-8);
        heights.add(72);

        // Action
        DoomMapVertexColumn column = new DoomMapVertexColumn(0, new Vector2Di(1, 2), heights);

        // Assert
        assertThat(column.getHeightCount()).isEqualTo(2);
        assertThat(column.getLowest()).isEqualTo(-8);
        assertThat(column.getHighest()).isEqualTo(72);
    }
}
