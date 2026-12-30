package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The boundaries of the two leaves of DoomBspLeafTestFixtures.splitRoom.
*/
class DoomBspLeafBoundaryTest
{
    private static final double EPS = 1.0e-6;

    private static DoomBspLeafBoundary boundaryOf(DoomMap map, int leaf)
    {
        return new DoomBspLeafBoundary(map, new DoomBspTree(map.getNodes()),
            new DoomBspLeafPolygons(map).getPolygon(leaf), leaf);
    }

    @Test
    void given_leafSplitByAPartition_when_bounded_then_threeWallsAndTheOpeningOfTheNode()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();

        // Action
        final DoomBspLeafBoundary boundary = boundaryOf(map, 0);

        // Assert
        assertThat(boundary.getLeaf()).isEqualTo(0);
        assertThat(boundary.getEdgeCount()).isEqualTo(4);
        int walls = 0;
        int segs = 0;
        for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
            if ( boundary.isWall(i) ) {
                walls++;
                segs |= 1 << boundary.getEdgeLineSegment(i);
                assertThat(boundary.getEdgePartitionNode(i)).isEqualTo(DoomBspTree.NO_NODE);
            } else {
                assertThat(boundary.getEdgeLineSegment(i)).isEqualTo(DoomBspLeafBoundary.NO_LINE_SEGMENT);
                assertThat(boundary.getEdgePartitionNode(i)).isEqualTo(0);
                assertThat(boundary.getEdgeStart(i).x()).isCloseTo(64.0, offset(EPS));
                assertThat(boundary.getEdgeEnd(i).x()).isCloseTo(64.0, offset(EPS));
            }
        }
        assertThat(walls).isEqualTo(3);
        assertThat(segs).isEqualTo(0b111);
    }

    @Test
    void given_leaf_when_bounded_then_centerIsInsideAndEdgesAreClosed()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();

        // Action
        final DoomBspLeafBoundary boundary = boundaryOf(map, 1);
        final Vector2Dd center = boundary.getCenter();

        // Assert
        assertThat(center.x()).isCloseTo(32.0, offset(EPS));
        assertThat(center.y()).isCloseTo(64.0, offset(EPS));
        for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
            final Vector2Dd end = boundary.getEdgeEnd(i);
            final Vector2Dd next = boundary.getEdgeStart((i + 1) % boundary.getEdgeCount());
            assertThat(end.x()).isCloseTo(next.x(), offset(EPS));
            assertThat(end.y()).isCloseTo(next.y(), offset(EPS));
        }
    }

    @Test
    void given_leafWithoutArea_when_bounded_then_noEdges()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();

        // Action
        final DoomBspLeafBoundary boundary =
            new DoomBspLeafBoundary(map, new DoomBspTree(map.getNodes()), new ArrayList<Vector2Dd>(), 0);

        // Assert
        assertThat(boundary.getEdgeCount()).isEqualTo(0);
        assertThat(boundary.getCenter().x()).isCloseTo(0.0, offset(EPS));
    }
}
