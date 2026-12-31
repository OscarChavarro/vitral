#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafObjects.h"

constexpr int BinarySpacePartitionLeafObjects::NO_LIST;

/**
The box of an object, with a margin for the rounding of its distance to a plane
*/
static AxisAlignedBoundingBox
boxOf(const java::ArrayList<double> &boxes, int object)
{
    constexpr double ROUNDING = 1e-14;
    double largest = 0;
    for ( int k = 0; k < 6; k++ ) {
        largest = java::Math::max(largest, java::Math::abs(boxes.get(6*object + k)));
    }
    const double margin = ROUNDING*largest;
    const Vector3Dd margins(margin, margin, margin);
    return AxisAlignedBoundingBox(
        Vector3Dd(boxes.get(6*object), boxes.get(6*object + 1), boxes.get(6*object + 2)).subtract(margins),
        Vector3Dd(boxes.get(6*object + 3), boxes.get(6*object + 4), boxes.get(6*object + 5)).add(margins));
}

static bool
isEmpty(const AxisAlignedBoundingBox &box)
{
    return box.extent(0) < 0 || box.extent(1) < 0 || box.extent(2) < 0;
}

/**
@return how many lists there are
*/
int
BinarySpacePartitionLeafObjects::numberLists(const BinarySpacePartitionTree &tree)
{
    int count = tree.getLeafCount();
    for ( int i = 0; i < tree.getNodeCount(); i++ ) {
        const BinarySpacePartitionElement node = BinarySpacePartitionElement::ofNode(i);
        for ( int side = 0; side < 2; side++ ) {
            const BinarySpacePartitionElement &child = tree.getChild(node, side);
            const bool isRepeated = side == 1 && child.equals(tree.getChild(node, 0));
            if ( child.isNode() ) {
                listOfSide.add(NO_LIST);
            } else if ( tree.getParent(child).equals(node) && !isRepeated ) {
                listOfSide.add(child.getIndex());
            } else {
                listOfSide.add(count++);
            }
        }
    }
    return count;
}

BinarySpacePartitionLeafObjects::BinarySpacePartitionLeafObjects(const BinarySpacePartitionTree &tree,
    const java::ArrayList<double> &boxes): objectCount((int)(boxes.size()/6))
{
    const int listCount = numberLists(tree);
    for ( int i = 0; i <= listCount; i++ ) {
        firstOfList.add(0);
    }

    // Each object with each one of its lists, by object
    java::ArrayList<int> foundLists;
    java::ArrayList<int> foundObjects;
    java::ArrayList<int> pendingNodes;
    const BinarySpacePartitionElement root = tree.getRoot();
    for ( int i = 0; i < objectCount; i++ ) {
        const AxisAlignedBoundingBox box = boxOf(boxes, i);
        if ( isEmpty(box) ) {
            continue;
        }
        if ( root.isNode() ) {
            pendingNodes.add(root.getIndex());
        } else {
            foundLists.add(0);
            foundObjects.add(i);
        }
        while ( !pendingNodes.isEmpty() ) {
            const int index = pendingNodes.remove(pendingNodes.size() - 1);
            const BinarySpacePartitionElement node = BinarySpacePartitionElement::ofNode(index);
            const int sides = tree.getSidesOfBox(node, box);
            for ( int side = 0; side < 2; side++ ) {
                if ( (sides & (side == 0 ? BinarySpacePartitionTree::FRONT : BinarySpacePartitionTree::BACK)) == 0 ) {
                    continue;
                }
                if ( getList(index, side) == NO_LIST ) {
                    pendingNodes.add(tree.getChild(node, side).getIndex());
                } else {
                    foundLists.add(getList(index, side));
                    foundObjects.add(i);
                }
            }
        }
    }

    // And now by list, in the same order
    for ( long i = 0; i < foundLists.size(); i++ ) {
        const int end = foundLists.get(i) + 1;
        firstOfList.set(end, firstOfList.get(end) + 1);
        objects.add(0);
    }
    java::ArrayList<int> next(listCount);
    for ( int i = 0; i < listCount; i++ ) {
        firstOfList.set(i + 1, firstOfList.get(i + 1) + firstOfList.get(i));
        next.add(firstOfList.get(i));
    }
    for ( long i = 0; i < foundLists.size(); i++ ) {
        const int list = foundLists.get(i);
        objects.set(next.get(list), foundObjects.get(i));
        next.set(list, next.get(list) + 1);
    }
}
