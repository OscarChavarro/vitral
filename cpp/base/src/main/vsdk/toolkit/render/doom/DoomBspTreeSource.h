#ifndef __DOOM_BSP_TREE_SOURCE__
#define __DOOM_BSP_TREE_SOURCE__

#include "vsdk/toolkit/render/BinaryTreeSource.h"

class DoomBspTree;

/**
The BSP of a map of the Doom engine as a tree to draw: its leaves are the sub
sectors, the right child of a node is at its right and the left one at its
left.

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspTreeSource`.
*/
class DoomBspTreeSource final : public BinaryTreeSource {
  private:
    /// BORROW: valid while the source is used; never deleted here.
    const DoomBspTree &tree;

  public:
    /// BORROW: `inTree`: valid while the source is used; never deleted here.
    explicit DoomBspTreeSource(const DoomBspTree &inTree);

    int getNodeCount() const override;
    BinarySpacePartitionElement getRoot() const override;
    BinarySpacePartitionElement getChild(int node, int side) const override;
};

#endif
