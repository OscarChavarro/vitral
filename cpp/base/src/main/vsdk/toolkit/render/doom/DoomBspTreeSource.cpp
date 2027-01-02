#include "vsdk/toolkit/render/doom/DoomBspTreeSource.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

DoomBspTreeSource::DoomBspTreeSource(const DoomBspTree &inTree): tree(inTree)
{
}

int DoomBspTreeSource::getNodeCount() const
{
    return tree.getNumberOfNodes();
}

BinarySpacePartitionElement DoomBspTreeSource::getRoot() const
{
    return tree.getRoot() == DoomBspTree::NO_NODE ? BinarySpacePartitionElement() :
        BinarySpacePartitionElement::ofNode(tree.getRoot());
}

BinarySpacePartitionElement DoomBspTreeSource::getChild(int node, int side) const
{
    const int child = tree.getNode(node).getChild(side);
    const int index = DoomBspNode::indexOf(child);
    return DoomBspNode::isLeaf(child) ? BinarySpacePartitionElement::ofLeaf(index) :
        BinarySpacePartitionElement::ofNode(index);
}
