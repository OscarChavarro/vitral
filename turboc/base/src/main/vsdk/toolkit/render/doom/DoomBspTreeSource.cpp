#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeSource.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

DoomBspTreeSource::DoomBspTreeSource(const DoomBspTree &inTree)
    : tree(&inTree)
{
}

int DoomBspTreeSource::getNodeCount() const
{
    return (int)tree->getNumberOfNodes();
}

BinarySpacePartitionElement DoomBspTreeSource::getRoot() const
{
    if (tree->getRoot() == DoomBspTree::NO_NODE)
    {
        return BinarySpacePartitionElement();
    }
    return BinarySpacePartitionElement::ofNode((int)tree->getRoot());
}

BinarySpacePartitionElement DoomBspTreeSource::getChild(int node, int side) const
{
    const long child = tree->getNode(node).getChild(side);
    const int index = (int)DoomBspNode::indexOf(child);

    if (DoomBspNode::isLeaf(child))
    {
        return BinarySpacePartitionElement::ofLeaf(index);
    }
    return BinarySpacePartitionElement::ofNode(index);
}
