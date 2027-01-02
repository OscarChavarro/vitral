package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionElement;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionTree;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class BinaryTreeSourceTest
{
    private static final AxisAlignedBoundingBox BOX =
        new AxisAlignedBoundingBox(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

    /** The node 0 has the leaf 1 in front and the node 1 behind, whose two children are the leaf 0 */
    private static BinarySpacePartitionTree partition()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(new Vector3Dd(1, 0, 0), new Vector3Dd(0, 0, 0)));
        tree.addLeaf(BOX);
        tree.addLeaf(BOX);
        tree.addNode(0, BinarySpacePartitionElement.ofLeaf(1), BinarySpacePartitionElement.ofNode(1), BOX);
        tree.addNode(0, BinarySpacePartitionElement.ofLeaf(0), BinarySpacePartitionElement.ofLeaf(0), BOX);
        tree.finish();
        return tree;
    }

    @Test
    void given_aPartition_when_laidOut_then_theFrontIsAtTheRight()
    {
        final BinaryTreeLayout layout = new BinaryTreeLayout(new BinarySpacePartitionTreeSource(partition()));

        final int front = layout.getChildBox(0, 0);
        final int back = layout.getChildBox(0, 1);
        assertThat(layout.isLeaf(front)).isTrue();
        assertThat(layout.getElement(front)).isEqualTo(1);
        assertThat(layout.getBoxOfNode(1)).isEqualTo(back);
        assertThat(layout.getX(front)).isGreaterThan(layout.getX(back));
    }

    @Test
    void given_aSharedLeaf_when_laidOut_then_itHasABoxUnderEachNode()
    {
        final BinaryTreeLayout layout = new BinaryTreeLayout(new BinarySpacePartitionTreeSource(partition()));

        assertThat(layout.getNumberOfBoxes()).isEqualTo(5);
        assertThat(layout.getElement(3)).isZero();
        assertThat(layout.getElement(4)).isZero();
        assertThat(layout.getBoxOfLeaf(0)).isEqualTo(3);
    }

    @Test
    void given_aBranch_when_laidOut_then_itsTopIsTheRoot()
    {
        final BinaryTreeLayout layout = new BinaryTreeLayout(
            new BinarySpacePartitionTreeSource(partition(), BinarySpacePartitionElement.ofNode(1)));

        assertThat(layout.getNumberOfBoxes()).isEqualTo(3);
        assertThat(layout.getElement(0)).isEqualTo(1);
        assertThat(layout.getBoxOfNode(0)).isEqualTo(BinaryTreeLayout.NO_BOX);
    }

    @Test
    void given_aPartitionOfOneLeaf_when_laidOut_then_itIsOneBox()
    {
        final BinarySpacePartitionTree tree = new BinarySpacePartitionTree();
        tree.addLeaf(BOX);
        tree.finish();

        final BinaryTreeLayout layout = new BinaryTreeLayout(new BinarySpacePartitionTreeSource(tree));

        assertThat(layout.getNumberOfBoxes()).isEqualTo(1);
        assertThat(layout.isLeaf(0)).isTrue();
    }

    @Test
    void given_aDamagedTree_when_laidOut_then_whatDoesNotExistIsLeftOut()
    {
        // The node 0 has itself and a node that does not exist; the node 1, no element
        final BinaryTreeSource damaged = new BinaryTreeSource() {
            @Override
            public int getNodeCount()
            {
                return 2;
            }

            @Override
            public BinarySpacePartitionElement getRoot()
            {
                return BinarySpacePartitionElement.ofNode(1);
            }

            @Override
            public BinarySpacePartitionElement getChild(int node, int side)
            {
                if ( node == 1 ) {
                    return side == 0 ? BinarySpacePartitionElement.ofNode(0) : new BinarySpacePartitionElement();
                }
                return BinarySpacePartitionElement.ofNode(side == 0 ? 0 : 7);
            }
        };

        final BinaryTreeLayout layout = new BinaryTreeLayout(damaged);

        assertThat(layout.getNumberOfBoxes()).isEqualTo(2);
        assertThat(layout.getChildBox(1, 0)).isEqualTo(BinaryTreeLayout.NO_BOX);
        assertThat(layout.getChildBox(1, 1)).isEqualTo(BinaryTreeLayout.NO_BOX);
    }
}
