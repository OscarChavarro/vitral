#ifndef __BINARY_TREE_SOURCE__
#define __BINARY_TREE_SOURCE__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.h"

/**
A binary space partition as `BinaryTreeLayout` needs it to draw it: its nodes
and its leaves are named by their indexes. Each kind of tree has a class that
gives it: `BinarySpacePartitionTreeSource`, `DoomBspTreeSource`.

The tree can come from a damaged file: a child can be no element, a node that
does not exist, or a node that another one already has.

C++ port of Java's `vsdk.toolkit.render.BinaryTreeSource`.
*/
class BinaryTreeSource
{
  public:
    virtual ~BinaryTreeSource() {}

    virtual int getNodeCount() const = 0;

    /** The root of the drawing: a node, a leaf that is the whole tree, or no element for an empty drawing */
    virtual BinarySpacePartitionElement getRoot() const = 0;

    /** @param side 0 for the child drawn at the right of the node, 1 for the one at its left */
    virtual BinarySpacePartitionElement getChild(int node, int side) const = 0;
};

#endif
