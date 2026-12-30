package vsdk.toolkit.environment.geometry.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class DoomBspNodeTest
{
    @Test
    void childrenAndBoundsBySide()
    {
        // Arrange
        final Bounds2Di right = new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(10, 20));
        final Bounds2Di left = new Bounds2Di(new Vector2Di(-10, 0), new Vector2Di(0, 20));
        final DoomBspNode node = new DoomBspNode(new Vector2Di(0, 0), new Vector2Di(0, 20), right, left, 3,
            7 | DoomBspNode.LEAF_FLAG);

        // Assert
        expectEq(node.getChild(0), 3);
        expectEq(node.getChild(1), 0x8007);
        expectEq(node.getBounds(0), right);
        expectEq(node.getBounds(1), left);
        expectEq(node.getPartitionDirection(), new Vector2Di(0, 20));
    }

    @Test
    void subSectorFlag()
    {
        // Assert
        expectFalse(DoomBspNode.isLeaf(3));
        expectEq(DoomBspNode.indexOf(3), 3);
        expectTrue(DoomBspNode.isLeaf(0x8007));
        expectEq(DoomBspNode.indexOf(0x8007), 7);
        expectTrue(DoomBspNode.isLeaf(0xffff));
        expectEq(DoomBspNode.indexOf(0xffff), 0x7fff);
    }
}
