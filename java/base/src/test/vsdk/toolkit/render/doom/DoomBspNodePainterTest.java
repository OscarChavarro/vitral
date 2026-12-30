package vsdk.toolkit.render.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspPartitionLine;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
A node with its partition from (0, 0) in the direction (64, 0), its right box
from (-50, -50) to (50, 0) and its left box from (-50, 0) to (50, 50), at the
height 128, seen in a plan view of 400 x 200 pixels where a map unit is a
pixel.
*/
class DoomBspNodePainterTest
{
    private static final double EPS = 1.0e-6;
    private static final ColorRgb RED = new ColorRgb(1.0, 0.0, 0.0);
    private static final ColorRgb BLUE = new ColorRgb(0.0, 0.0, 1.0);

    private static DoomBspNode node()
    {
        return new DoomBspNode(new Vector2Di(0, 0), new Vector2Di(64, 0),
            new Bounds2Di(new Vector2Di(-50, -50), new Vector2Di(50, 0)),
            new Bounds2Di(new Vector2Di(-50, 0), new Vector2Di(50, 50)), 0, 1);
    }

    private static Camera planCamera()
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        double half = 100.0 * DoomViewerPlanView.FILL;
        DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
        camera.updateVectors();
        return camera;
    }

    private static void expectColor(Gizmo3DDrawList.Primitive primitive, double r, double g, double b)
    {
        final ColorRgb color = primitive.getColor(0);
        assertThat(color.getR()).isCloseTo(r, offset(EPS));
        assertThat(color.getG()).isCloseTo(g, offset(EPS));
        assertThat(color.getB()).isCloseTo(b, offset(EPS));
    }

    @Test
    void framesThenPartitionThenArrowAndSquare()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        DoomBspPartitionLine partition =
            new DoomBspPartitionLine(new Vector2Dd(-100.0, 0.0), new Vector2Dd(100.0, 0.0));

        // Action
        DoomBspNodePainter.paintNode(list, node(), partition, 128.0, planCamera(), RED, BLUE);

        // Assert
        assertThat(list.getPrimitives()).hasSize(4);
        Gizmo3DDrawList.Primitive rightFrame = list.getPrimitives().get(0);
        Gizmo3DDrawList.Primitive leftFrame = list.getPrimitives().get(1);
        Gizmo3DDrawList.Primitive line = list.getPrimitives().get(2);
        Gizmo3DDrawList.Primitive figure = list.getPrimitives().get(3);
        assertThat(rightFrame.getNumberOfVertices()).isEqualTo(4 * 6);
        assertThat(leftFrame.getNumberOfVertices()).isEqualTo(4 * 6);
        assertThat(line.getNumberOfVertices()).isEqualTo(6);
        assertThat(figure.getNumberOfVertices()).isEqualTo(6 + 3 + 6);
        expectColor(rightFrame, 1.0, 0.0, 0.0);
        expectColor(leftFrame, 0.0, 0.0, 1.0);
        expectColor(line, 0.0, 1.0, 1.0);
        expectColor(figure, 1.0, 0.0, 1.0);
        for ( int i = 0; i < figure.getNumberOfVertices(); i++ ) {
            assertThat(figure.getVertex(i).z()).isCloseTo(128.0, offset(EPS));
        }
        // The partition line is PARTITION_WIDTH pixels wide
        assertThat(Math.abs(line.getVertex(0).y())).isCloseTo(DoomBspNodePainter.PARTITION_WIDTH / 2.0,
            offset(EPS));
    }

    @Test
    void arrowEndsAtTheDirectionWithAFlatHead()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomBspNodePainter.paintNode(list, node(), null, 128.0, planCamera(), null, null);

        // Assert: the yellow frames and the figure, without the partition line
        assertThat(list.getPrimitives()).hasSize(3);
        expectColor(list.getPrimitives().get(0), 1.0, 1.0, 0.0);
        Gizmo3DDrawList.Primitive figure = list.getPrimitives().get(2);
        final double baseX = 64.0 - DoomBspNodePainter.HEAD_LENGTH;
        // The shaft goes from the origin to the base of the head
        assertThat(figure.getVertex(0).x()).isCloseTo(0.0, offset(EPS));
        assertThat(figure.getVertex(1).x()).isCloseTo(baseX, offset(EPS));
        // The head: the tip and the two corners of its base
        assertThat(figure.getVertex(6).x()).isCloseTo(64.0, offset(EPS));
        assertThat(figure.getVertex(6).y()).isCloseTo(0.0, offset(EPS));
        assertThat(figure.getVertex(7).x()).isCloseTo(baseX, offset(EPS));
        assertThat(figure.getVertex(7).y()).isCloseTo(DoomBspNodePainter.HEAD_WIDTH / 2.0, offset(EPS));
        assertThat(figure.getVertex(8).y()).isCloseTo(-DoomBspNodePainter.HEAD_WIDTH / 2.0, offset(EPS));
        // The square of the origin
        final double half = DoomBspNodePainter.ORIGIN_SIZE / 2.0;
        assertThat(figure.getVertex(9).x()).isCloseTo(-half, offset(EPS));
        assertThat(figure.getVertex(9).y()).isCloseTo(-half, offset(EPS));
        assertThat(figure.getVertex(11).x()).isCloseTo(half, offset(EPS));
        assertThat(figure.getVertex(11).y()).isCloseTo(half, offset(EPS));
    }

    @Test
    void shortArrowKeepsAShaft()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        DoomBspNode node = new DoomBspNode(new Vector2Di(0, 0), new Vector2Di(0, 20), new Bounds2Di(),
            new Bounds2Di(), 0, 1);

        // Action
        DoomBspNodePainter.paintNode(list, node, null, 0.0, planCamera(), null, null);

        // Assert: empty boxes have no frames, and the head is half of the arrow
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive figure = list.getPrimitives().get(0);
        assertThat(figure.getVertex(6).y()).isCloseTo(20.0, offset(EPS));
        assertThat(figure.getVertex(7).y()).isCloseTo(10.0, offset(EPS));
    }

    @Test
    void labelsOfTheNodeAndOfItsFrames()
    {
        // Arrange
        Gizmo2DDrawList labels = new Gizmo2DDrawList();

        // Action
        DoomBspNodePainter.paintLabels(labels, 5, false, node(), 128.0, planCamera(), RED, BLUE);

        // Assert
        assertThat(labels.getPrimitivesInDrawingOrder()).hasSize(3);
        assertThat(labels.getPrimitivesInDrawingOrder().get(0).getText()).isEqualTo("5");
        assertThat(labels.getPrimitivesInDrawingOrder().get(1).getText()).isEqualTo("right: 0");
        assertThat(labels.getPrimitivesInDrawingOrder().get(1).getColor().getR()).isCloseTo(1.0, offset(EPS));
        assertThat(labels.getPrimitivesInDrawingOrder().get(2).getColor().getB()).isCloseTo(1.0, offset(EPS));
        assertThat(labels.getPrimitivesInDrawingOrder().get(2).getText()).isEqualTo("left: 1");
        // The number is at the right of the square, in the middle of the view
        assertThat(labels.getPrimitivesInDrawingOrder().get(0).getX(0)).isCloseTo(
            200.0 + DoomBspNodePainter.ORIGIN_SIZE / 2.0 + DoomBspNodePainter.LABEL_GAP, offset(1.0e-3));
    }

    @Test
    void theRootSaysItIs()
    {
        // Arrange
        Gizmo2DDrawList labels = new Gizmo2DDrawList();

        // Action
        DoomBspNodePainter.paintLabels(labels, 237, true, node(), 128.0, planCamera(), null, null);

        // Assert
        assertThat(labels.getPrimitivesInDrawingOrder().get(0).getText()).isEqualTo("237 (root)");
        assertThat(DoomBspNodePainter.getName(12, false)).isEqualTo("12");
        assertThat(DoomBspNodePainter.getChildName(258)).isEqualTo("258");
        assertThat(DoomBspNodePainter.getChildName(59 | DoomBspNode.LEAF_FLAG)).isEqualTo("s59");
    }
}
