package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the presentations of a bounding box.
*/
class BoundingBoxPainterTest
{
    private static final double EPS = 1.0e-9;
    private static final double[] BOX = {-1, -2, -3, 3, 2, 1};

    @Test
    void given_box_when_edgesPainted_then_areTwelveAxisAlignedEdgesOfItsSides()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        BoundingBoxPainter.paintEdges(list, BOX);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive edges = list.getPrimitives().get(0);
        assertThat(edges.getNumberOfVertices()).isEqualTo(12 * 2);
        assertThat(edges.getLineWidth()).isEqualTo(1.0);
        assertThat(edges.getColor(0)).isEqualTo(BoundingBoxPainter.EDGES_COLOR);
        double[] sides = {4, 4, 4};
        for ( int i = 0; i < 12; i++ ) {
            Vector3Dd d = edges.getVertex(2*i + 1).subtract(edges.getVertex(2*i));
            int axis = i / 4;
            assertThat(d.length()).isCloseTo(sides[axis], offset(EPS));
            assertThat(new double[] {d.x(), d.y(), d.z()}[axis])
                .isCloseTo(sides[axis], offset(EPS));
        }
    }

    @Test
    void given_box_when_selectionCornersPainted_then_areTheSegmentsOfSelectionCorners()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        Vector3Dd[] segments = SelectionCorners.buildSegments(BOX);

        // Action
        BoundingBoxPainter.paintSelectionCorners(list, BOX);

        // Assert
        Gizmo3DDrawList.Primitive corners = list.getPrimitives().get(0);
        assertThat(corners.getNumberOfVertices()).isEqualTo(segments.length);
        assertThat(corners.getColor(0)).isEqualTo(SelectionCorners.getDefaultColor());
        for ( int i = 0; i < segments.length; i++ ) {
            assertThat(corners.getVertex(i).subtract(segments[i]).length())
                .isCloseTo(0, offset(EPS));
        }
    }

    @Test
    void given_missingOrIncompleteBox_when_painted_then_addsNothing()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        BoundingBoxPainter.paintEdges(list, null);
        BoundingBoxPainter.paintEdges(list, new double[] {0, 0, 0});
        BoundingBoxPainter.paintSelectionCorners(list, null);
        BoundingBoxPainter.paintSelectionCorners(list, new double[] {0, 0, 0});

        // Assert
        assertThat(list.getPrimitives()).isEmpty();
    }
}
