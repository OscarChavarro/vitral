package vsdk.toolkit.render;

import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionElement;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionTree;

/**
A `BinarySpacePartitionTree`, or the branch of one of its elements, as a tree
to draw. The child in front of the plane of a node is at its right, and the one
behind it at its left.
*/
public final class BinarySpacePartitionTreeSource implements BinaryTreeSource
{
    /// BORROW: valid while the source is used.
    private final BinarySpacePartitionTree tree;
    private final BinarySpacePartitionElement root;

    /** The first tree of the partition */
    /// BORROW: `inTree`: valid while the source is used.
    public BinarySpacePartitionTreeSource(BinarySpacePartitionTree inTree)
    {
        this(inTree, inTree.getRoot());
    }

    /** @param inRoot the root of another tree of the partition, or the top of a branch */
    /// BORROW: `inTree`: valid while the source is used.
    public BinarySpacePartitionTreeSource(BinarySpacePartitionTree inTree, BinarySpacePartitionElement inRoot)
    {
        tree = inTree;
        root = inRoot;
    }

    @Override
    public int getNodeCount()
    {
        return tree.getNodeCount();
    }

    @Override
    public BinarySpacePartitionElement getRoot()
    {
        return root;
    }

    @Override
    public BinarySpacePartitionElement getChild(int node, int side)
    {
        return tree.getChild(BinarySpacePartitionElement.ofNode(node), side);
    }
}
