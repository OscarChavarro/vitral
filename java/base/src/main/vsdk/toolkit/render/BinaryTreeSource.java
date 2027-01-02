package vsdk.toolkit.render;

import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionElement;

/**
A binary space partition as `BinaryTreeLayout` needs it to draw it: its nodes
and its leaves are named by their indexes. Each kind of tree has a class that
gives it: `BinarySpacePartitionTreeSource`, `DoomBspTreeSource`.

The tree can come from a damaged file: a child can be no element, a node that
does not exist, or a node that another one already has.
*/
public interface BinaryTreeSource
{
    int getNodeCount();

    /** The root of the drawing: a node, a leaf that is the whole tree, or no element for an empty drawing */
    BinarySpacePartitionElement getRoot();

    /** @param side 0 for the child drawn at the right of the node, 1 for the one at its left */
    BinarySpacePartitionElement getChild(int node, int side);
}
