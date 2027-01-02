package vsdk.toolkit.render.doom;

import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionElement;
import vsdk.toolkit.render.BinaryTreeSource;

/**
The BSP of a map of the Doom engine as a tree to draw: its leaves are the sub
sectors, the right child of a node is at its right and the left one at its
left.
*/
public final class DoomBspTreeSource implements BinaryTreeSource
{
    /// BORROW: valid while the source is used.
    private final DoomBspTree tree;

    /// BORROW: `inTree`: valid while the source is used.
    public DoomBspTreeSource(DoomBspTree inTree)
    {
        tree = inTree;
    }

    @Override
    public int getNodeCount()
    {
        return tree.getNumberOfNodes();
    }

    @Override
    public BinarySpacePartitionElement getRoot()
    {
        return tree.getRoot() == DoomBspTree.NO_NODE ? new BinarySpacePartitionElement() :
            BinarySpacePartitionElement.ofNode(tree.getRoot());
    }

    @Override
    public BinarySpacePartitionElement getChild(int node, int side)
    {
        final int child = tree.getNode(node).getChild(side);
        final int index = DoomBspNode.indexOf(child);
        return DoomBspNode.isLeaf(child) ? BinarySpacePartitionElement.ofLeaf(index) :
            BinarySpacePartitionElement.ofNode(index);
    }
}
