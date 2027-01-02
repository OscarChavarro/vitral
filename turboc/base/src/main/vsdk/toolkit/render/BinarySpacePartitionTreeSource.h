#ifndef __BSP_TREE_SOURCE__
#define __BSP_TREE_SOURCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/BinaryTreeSource.h"

class BinarySpacePartitionTree;

/**
A `BinarySpacePartitionTree`, or the branch of one of its elements, as a tree
to draw. The child in front of the plane of a node is at its right, and the one
behind it at its left.

C++ port of Java's `vsdk.toolkit.render.BinarySpacePartitionTreeSource`.
*/
class BinarySpacePartitionTreeSource : public BinaryTreeSource
{
  private:
    /// BORROW: valid while the source is used; never deleted here.
    const BinarySpacePartitionTree *tree;
    BinarySpacePartitionElement root;

  public:
    /** The first tree of the partition */
    /// BORROW: `inTree`: valid while the source is used; never deleted here.
    explicit BinarySpacePartitionTreeSource(const BinarySpacePartitionTree &inTree);

    /** @param inRoot the root of another tree of the partition, or the top of a branch */
    /// BORROW: `inTree`: valid while the source is used; never deleted here.
    BinarySpacePartitionTreeSource(const BinarySpacePartitionTree &inTree, const BinarySpacePartitionElement &inRoot);

    virtual int getNodeCount() const;
    virtual BinarySpacePartitionElement getRoot() const;
    virtual BinarySpacePartitionElement getChild(int node, int side) const;
};

#endif
