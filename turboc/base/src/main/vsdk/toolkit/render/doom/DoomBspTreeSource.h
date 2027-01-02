#ifndef __DOOM_BSP_TREE_SOURCE__
#define __DOOM_BSP_TREE_SOURCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/BinaryTreeSource.h"

class DoomBspTree;

/**
The BSP of a map of the Doom engine as a tree to draw: its leaves are the sub
sectors, the right child of a node is at its right and the left one at its
left.

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspTreeSource`.
*/
class DoomBspTreeSource : public BinaryTreeSource
{
  private:
    /// BORROW: valid while the source is used; never deleted here.
    const DoomBspTree *tree;

  public:
    /// BORROW: `inTree`: valid while the source is used; never deleted here.
    explicit DoomBspTreeSource(const DoomBspTree &inTree);

    virtual int getNodeCount() const;
    virtual BinarySpacePartitionElement getRoot() const;
    virtual BinarySpacePartitionElement getChild(int node, int side) const;
};

#endif
