package vsdk.toolkit.render;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.render.doom.DoomBspTreeSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Trees written as the node builders do, the root last.
*/
class BinaryTreeLayoutTest
{
    private static final double EPS = 1.0e-9;

    private static DoomBspNode node(int rightChild, int leftChild)
    {
        return new DoomBspNode(new Vector2Di(0, 0), new Vector2Di(0, 64), new Bounds2Di(), new Bounds2Di(),
            rightChild, leftChild);
    }

    private static int leaf(int index)
    {
        return index | DoomBspNode.LEAF_FLAG;
    }

    /** Node 2 has node 0 at its right and node 1 at its left; nodes 0 and 1 have the leaves 0 to 3 */
    private static DoomBspTree balanced()
    {
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(node(leaf(0), leaf(1)));
        nodes.add(node(leaf(2), leaf(3)));
        nodes.add(node(0, 1));
        return new DoomBspTree(nodes);
    }

    /** A chain to the left: node 2 has the leaf 0 at its right and node 1 at its left, and so on */
    private static DoomBspTree chain()
    {
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(node(leaf(2), leaf(3)));
        nodes.add(node(leaf(1), 0));
        nodes.add(node(leaf(0), 1));
        return new DoomBspTree(nodes);
    }

    @Test
    void boxesGoInTheOrderOfTheLevelsFromTheRoot()
    {
        // Action
        final BinaryTreeLayout layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert: the root, its left and its right child, then the four leaves
        assertThat(layout.getNumberOfBoxes()).isEqualTo(7);
        assertThat(layout.getElement(0)).isEqualTo(2);
        assertThat(layout.getElement(1)).isEqualTo(1);
        assertThat(layout.getElement(2)).isEqualTo(0);
        assertThat(layout.isLeaf(3)).isTrue();
        assertThat(layout.getBoxOfNode(2)).isEqualTo(0);
        assertThat(layout.getChildBox(0, 0)).isEqualTo(2);
        assertThat(layout.getChildBox(0, 1)).isEqualTo(1);
        assertThat(layout.getParent(5)).isEqualTo(2);
        assertThat(layout.getDepth(6)).isEqualTo(2);
        assertThat(layout.getY(6)).isCloseTo(2 * BinaryTreeLayout.LEVEL_HEIGHT, offset(EPS));
    }

    @Test
    void theLeavesArePackedWithTheGap()
    {
        // Action
        final BinaryTreeLayout layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert: the root at the origin, symmetric, and the four leaves side by side with GAP between them
        final double leafStep = BinaryTreeLayout.LEAF_WIDTH + BinaryTreeLayout.GAP;
        assertThat(layout.getX(0)).isCloseTo(0.0, offset(EPS));
        assertThat(layout.getX(1)).isCloseTo(-leafStep, offset(EPS));
        assertThat(layout.getX(2)).isCloseTo(leafStep, offset(EPS));
        for ( int box = 3; box < 6; box++ ) {
            assertThat(layout.getX(box + 1) - layout.getX(box)).isCloseTo(leafStep, offset(EPS));
        }
        final double[] bounds = layout.calculateBounds();
        assertThat(bounds[0]).isCloseTo(-1.5 * leafStep - BinaryTreeLayout.LEAF_WIDTH / 2.0, offset(EPS));
        assertThat(bounds[2]).isCloseTo(-bounds[0], offset(EPS));
    }

    @Test
    void aLeafNearTheRootDoesNotWidenTheLevelsBelowIt()
    {
        // Action
        final BinaryTreeLayout layout = new BinaryTreeLayout(new DoomBspTreeSource(chain()));

        // Assert: the leaf 0 at the right of the root is nearer to the subtree of the left than a whole column away
        final int leafOfTheRoot = layout.getChildBox(0, 0);
        final int nodeOfTheLeft = layout.getChildBox(0, 1);
        assertThat(layout.isLeaf(leafOfTheRoot)).isTrue();
        assertThat(layout.getX(leafOfTheRoot) - layout.getX(nodeOfTheLeft)).isCloseTo(
            (BinaryTreeLayout.NODE_WIDTH + BinaryTreeLayout.LEAF_WIDTH) / 2.0 + BinaryTreeLayout.GAP,
            offset(EPS));
    }

    @Test
    void childrenHaveColorsOfTheirOwn()
    {
        // Action
        final BinaryTreeLayout layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert
        final ColorRgb right = layout.getChildColor(2, 0);
        final ColorRgb left = layout.getChildColor(2, 1);
        assertThat(right.getR()).isCloseTo(layout.getColor(2).getR(), offset(EPS));
        assertThat(ColorRgb.distance(right, left)).isGreaterThan(0.1);
        assertThat(layout.getChildColor(7, 0)).isNull();
        // The first color is a pastel red
        assertThat(BinaryTreeLayout.colorOf(0).getR()).isGreaterThan(BinaryTreeLayout.colorOf(0).getG());
    }

    @Test
    void picksTheNodeUnderAPoint()
    {
        // Arrange
        final BinaryTreeLayout layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert
        assertThat(layout.pickNode(0.0, 0.0)).isEqualTo(2);
        assertThat(layout.pickNode(layout.getX(2) + 5.0, layout.getY(2) - 5.0)).isEqualTo(0);
        assertThat(layout.pickNode(layout.getX(3), layout.getY(3))).isEqualTo(-1);
        assertThat(layout.pickNode(1000.0, 0.0)).isEqualTo(-1);
    }

    @Test
    void boxesOfNodesAndOfLeavesArePicked()
    {
        // Action
        final BinaryTreeLayout layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));
        final int leaf = layout.getElement(3);

        // Assert
        assertThat(layout.isLeaf(3)).isTrue();
        assertThat(layout.pickBox(0.0, 0.0)).isEqualTo(0);
        assertThat(layout.pickBox(layout.getX(3), layout.getY(3))).isEqualTo(3);
        assertThat(layout.pickBox(1000.0, 0.0)).isEqualTo(BinaryTreeLayout.NO_BOX);
        assertThat(layout.getBoxOfLeaf(leaf)).isEqualTo(3);
        assertThat(layout.getBoxOfLeaf(99)).isEqualTo(BinaryTreeLayout.NO_BOX);
    }

    @Test
    void aTreeWithoutRootHasNoBoxes()
    {
        // Action
        final BinaryTreeLayout layout = new BinaryTreeLayout(new DoomBspTreeSource(new DoomBspTree(new ArrayList<DoomBspNode>())));

        // Assert
        assertThat(layout.getNumberOfBoxes()).isEqualTo(0);
        assertThat(layout.getBoxOfNode(0)).isEqualTo(BinaryTreeLayout.NO_BOX);
    }
}
