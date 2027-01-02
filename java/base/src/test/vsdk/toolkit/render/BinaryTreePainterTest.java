package vsdk.toolkit.render;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.render.doom.DoomBspTreeSource;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
A root (node 0) with two leaves, seen at the scale 1 in a view of 200 x 100 pixels centered on the root.
*/
class BinaryTreePainterTest
{
    private static final double EPS = 1.0e-9;

    private static BinaryTreeLayout layout()
    {
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(new DoomBspNode(new Vector2Di(0, 0), new Vector2Di(0, 64), new Bounds2Di(), new Bounds2Di(),
            5 | DoomBspNode.LEAF_FLAG, 6 | DoomBspNode.LEAF_FLAG));
        return new BinaryTreeLayout(new DoomBspTreeSource(new DoomBspTree(nodes)));
    }

    private static List<Gizmo2DDrawList.Primitive> paint(ColorRgb[] selections, double scale)
    {
        return paint(selections, null, scale);
    }

    private static List<Gizmo2DDrawList.Primitive> paint(ColorRgb[] selections, ColorRgb[] leafSelections,
                                                         double scale)
    {
        Gizmo2DDrawList out = new Gizmo2DDrawList();
        BinaryTreePainter.paintTree(out, layout(), selections, leafSelections, 0.0, 0.0, scale, 200.0, 100.0);
        return out.getPrimitivesInDrawingOrder();
    }

    @Test
    void arcsThenBoxesWithTheirIndexes()
    {
        // Action
        final List<Gizmo2DDrawList.Primitive> primitives = paint(null, 1.0);

        // Assert: two arcs, then a frame, a fill and a text for each of the three boxes
        assertThat(primitives).hasSize(2 + 3 * 3);
        assertThat(primitives.get(0).getKind()).isEqualTo(Gizmo2DDrawList.Kind.LINE);
        assertThat(primitives.get(4).getX(0)).isCloseTo(100.0, offset(EPS));
        assertThat(primitives.get(4).getText()).isEqualTo("0");
        assertThat(primitives.get(7).getText()).isEqualTo("s6");
        assertThat(primitives.get(10).getText()).isEqualTo("s5");
        // The arc to the left leaf starts under the root and ends over the leaf
        assertThat(primitives.get(0).getY(0)).isCloseTo(50.0 + BinaryTreeLayout.NODE_HEIGHT / 2.0, offset(EPS));
    }

    @Test
    void aSelectedNodeHasAThickFrameOfItsColor()
    {
        // Arrange
        final ColorRgb blue = new ColorRgb(0.0, 0.0, 1.0);

        // Action
        final List<Gizmo2DDrawList.Primitive> primitives = paint(new ColorRgb[] {blue}, 1.0);

        // Assert
        final Gizmo2DDrawList.Primitive frame = primitives.get(2);
        assertThat(frame.getColor().getB()).isCloseTo(1.0, offset(EPS));
        assertThat(frame.getX(0)).isCloseTo(
            100.0 - BinaryTreeLayout.NODE_WIDTH / 2.0 - BinaryTreePainter.SELECTION_WIDTH, offset(EPS));
    }

    @Test
    void aSelectedLeafHasAThickFrameOfItsColor()
    {
        // Arrange: the leaf 6, the left child, is the second box
        final ColorRgb red = new ColorRgb(1.0, 0.0, 0.0);
        final ColorRgb[] leafSelections = new ColorRgb[7];
        leafSelections[6] = red;

        // Action
        final List<Gizmo2DDrawList.Primitive> primitives = paint(null, leafSelections, 1.0);

        // Assert: the frame of the root is not selected, the one of the leaf 6 is red and wider
        assertThat(primitives.get(2).getColor().getR()).isLessThan(0.5);
        final Gizmo2DDrawList.Primitive frame = primitives.get(5);
        assertThat(frame.getColor().getR()).isCloseTo(1.0, offset(EPS));
        assertThat(frame.getX(1) - frame.getX(0)).isCloseTo(
            BinaryTreeLayout.LEAF_WIDTH + 2.0 * BinaryTreePainter.SELECTION_WIDTH, offset(EPS));
    }

    @Test
    void smallTextsAreLeftOutAndPixelsGoBackToTheDrawing()
    {
        // Action
        final List<Gizmo2DDrawList.Primitive> primitives = paint(null, 0.25);
        final double[] point = BinaryTreePainter.toDrawing(150.0, 50.0, 0.0, 0.0, 0.25, 200.0, 100.0);

        // Assert
        assertThat(primitives).hasSize(2 + 3 * 2);
        assertThat(point[0]).isCloseTo(200.0, offset(EPS));
        assertThat(point[1]).isCloseTo(0.0, offset(EPS));
    }
}
