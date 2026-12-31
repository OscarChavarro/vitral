#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"

constexpr int BinarySpacePartitionTree::FRONT;
constexpr int BinarySpacePartitionTree::BACK;

BinarySpacePartitionTree::~BinarySpacePartitionTree()
{
    for ( int i = 0; i < getPlaneCount(); i++ ) {
        delete planes.get(i);
    }
}

void
BinarySpacePartitionTree::checkNotFinished() const
{
    if ( finished ) {
        throw java::IllegalStateException("The binary space partition is finished");
    }
}

int
BinarySpacePartitionTree::addPlane(const InfinitePlane &plane)
{
    checkNotFinished();
    planes.add(new InfinitePlane(plane));
    return getPlaneCount() - 1;
}

int
BinarySpacePartitionTree::addNode(int planeIndex, const BinarySpacePartitionElement &front,
    const BinarySpacePartitionElement &back, const AxisAlignedBoundingBox &bounds)
{
    checkNotFinished();
    nodes.add(_BinarySpacePartitionNode(planeIndex, front, back, bounds));
    nodeParents.add(BinarySpacePartitionElement());
    return getNodeCount() - 1;
}

int
BinarySpacePartitionTree::addLeaf(const AxisAlignedBoundingBox &bounds)
{
    checkNotFinished();
    leaves.add(_BinarySpacePartitionLeaf(bounds));
    leafParents.add(BinarySpacePartitionElement());
    return getLeafCount() - 1;
}

void
BinarySpacePartitionTree::finish()
{
    checkNotFinished();
    if ( leaves.isEmpty() ) {
        throw java::IllegalArgumentException("A binary space partition needs at least one leaf");
    }
    for ( int i = 0; i < getNodeCount(); i++ ) {
        const int planeIndex = nodes.get(i).getPlaneIndex();
        if ( planeIndex < 0 || planeIndex >= getPlaneCount() ) {
            throw java::IllegalArgumentException(
                java::String::format("The node %d has the plane %d, of %d", i, planeIndex, getPlaneCount()));
        }
        setParent(nodes.get(i).getChild(0), i);
        setParent(nodes.get(i).getChild(1), i);
    }
    checkRoots();
    finished = true;
}

void
BinarySpacePartitionTree::checkRoots() const
{
    // All the nodes below the ones without a parent: those of a cycle are not
    java::ArrayList<int> reached(getNodeCount());
    for ( int i = 0; i < getNodeCount(); i++ ) {
        if ( nodeParents.get(i).isNone() ) {
            reached.add(i);
        }
    }
    if ( getNodeCount() > 0 && !nodeParents.get(0).isNone() ) {
        throw java::IllegalArgumentException("The node 0 is not the root of a tree");
    }
    for ( int i = 0; i < (int)reached.size(); i++ ) {
        for ( int side = 0; side < 2; side++ ) {
            const BinarySpacePartitionElement &child = nodes.get(reached.get(i)).getChild(side);
            if ( child.isNode() ) {
                reached.add(child.getIndex());
            }
        }
    }
    if ( (int)reached.size() != getNodeCount() ) {
        throw java::IllegalArgumentException("Some nodes are in no tree: they form a cycle");
    }
}

void
BinarySpacePartitionTree::setParent(const BinarySpacePartitionElement &child, int parentIndex)
{
    const int count = child.isLeaf() ? getLeafCount() : getNodeCount();
    if ( child.isNone() || child.getIndex() >= count ) {
        throw java::IllegalArgumentException(
            java::String::format("The node %d has a child that does not exist", parentIndex));
    }
    if ( child.isLeaf() ) {
        leafParents.set(child.getIndex(), BinarySpacePartitionElement::ofNode(parentIndex));
        return;
    }
    if ( !getParent(child).isNone() ) {
        throw java::IllegalArgumentException(
            java::String::format("The node %d is the child of two nodes", child.getIndex()));
    }
    nodeParents.set(child.getIndex(), BinarySpacePartitionElement::ofNode(parentIndex));
}

BinarySpacePartitionElement
BinarySpacePartitionTree::getRoot() const
{
    return nodes.isEmpty() ? BinarySpacePartitionElement::ofLeaf(0) : BinarySpacePartitionElement::ofNode(0);
}

int
BinarySpacePartitionTree::findLeaf(const Vector3Dd &point, const BinarySpacePartitionElement &start) const
{
    BinarySpacePartitionElement element = start;
    while ( !element.isLeaf() ) {
        element = getChild(element, getPlaneOf(element).pointDistance(point) > 0 ? 0 : 1);
    }
    return element.getIndex();
}
