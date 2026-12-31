#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"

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
        throw IllegalStateException("The binary space partition is finished");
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
        throw IllegalArgumentException("A binary space partition needs at least one leaf");
    }
    for ( int i = 0; i < getNodeCount(); i++ ) {
        const int planeIndex = nodes.get(i).getPlaneIndex();
        if ( planeIndex < 0 || planeIndex >= getPlaneCount() ) {
            String message("The node ");
            message += String::valueOf(i);
            message += " has the plane ";
            message += String::valueOf(planeIndex);
            message += ", of ";
            message += String::valueOf(getPlaneCount());
            throw IllegalArgumentException(message);
        }
        setParent(nodes.get(i).getChild(0), i);
        setParent(nodes.get(i).getChild(1), i);
    }
    checkRoots();
    finished = TRUE;
}

void
BinarySpacePartitionTree::checkRoots() const
{
    // All the nodes below the ones without a parent: those of a cycle are not
    ArrayList<int> reached(getNodeCount());
    int i;
    for ( i = 0; i < getNodeCount(); i++ ) {
        if ( nodeParents.get(i).isNone() ) {
            reached.add(i);
        }
    }
    if ( getNodeCount() > 0 && !nodeParents.get(0).isNone() ) {
        throw IllegalArgumentException("The node 0 is not the root of a tree");
    }
    for ( i = 0; i < (int)reached.size(); i++ ) {
        for ( int side = 0; side < 2; side++ ) {
            const BinarySpacePartitionElement &child = nodes.get(reached.get(i)).getChild(side);
            if ( child.isNode() ) {
                reached.add(child.getIndex());
            }
        }
    }
    if ( (int)reached.size() != getNodeCount() ) {
        throw IllegalArgumentException("Some nodes are in no tree: they form a cycle");
    }
}

void
BinarySpacePartitionTree::setParent(const BinarySpacePartitionElement &child, int parentIndex)
{
    const int count = child.isLeaf() ? getLeafCount() : getNodeCount();
    if ( child.isNone() || child.getIndex() >= count ) {
        String message("The node ");
        message += String::valueOf(parentIndex);
        message += " has a child that does not exist";
        throw IllegalArgumentException(message);
    }
    if ( child.isLeaf() ) {
        leafParents.set(child.getIndex(), BinarySpacePartitionElement::ofNode(parentIndex));
        return;
    }
    if ( !getParent(child).isNone() ) {
        String message("The node ");
        message += String::valueOf(child.getIndex());
        message += " is the child of two nodes";
        throw IllegalArgumentException(message);
    }
    nodeParents.set(child.getIndex(), BinarySpacePartitionElement::ofNode(parentIndex));
}

BinarySpacePartitionElement
BinarySpacePartitionTree::getRoot() const
{
    if ( nodes.isEmpty() ) {
        return BinarySpacePartitionElement::ofLeaf(0);
    }
    return BinarySpacePartitionElement::ofNode(0);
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
