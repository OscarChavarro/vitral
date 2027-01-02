#include "vsdk/toolkit/render/BinarySpacePartitionTreeSource.h"

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"

BinarySpacePartitionTreeSource::BinarySpacePartitionTreeSource(const BinarySpacePartitionTree &inTree)
    : BinarySpacePartitionTreeSource(inTree, inTree.getRoot())
{
}

BinarySpacePartitionTreeSource::BinarySpacePartitionTreeSource(const BinarySpacePartitionTree &inTree,
    const BinarySpacePartitionElement &inRoot)
    : tree(inTree), root(inRoot)
{
}

int BinarySpacePartitionTreeSource::getNodeCount() const
{
    return tree.getNodeCount();
}

BinarySpacePartitionElement BinarySpacePartitionTreeSource::getRoot() const
{
    return root;
}

BinarySpacePartitionElement BinarySpacePartitionTreeSource::getChild(int node, int side) const
{
    return tree.getChild(BinarySpacePartitionElement::ofNode(node), side);
}
