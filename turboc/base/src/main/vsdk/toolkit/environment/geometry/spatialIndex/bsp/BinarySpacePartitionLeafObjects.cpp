#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafObjects.h"

/**
The box of an object, with a margin for the rounding of its distance to a plane
*/
static AxisAlignedBoundingBox
boxOf(const ArrayList<double> &boxes, int object)
{
    const double ROUNDING = 1e-14;
    double largest = 0;
    for ( int k = 0; k < 6; k++ ) {
        largest = Math::max(largest, Math::abs(boxes.get(6L*object + k)));
    }
    const double margin = ROUNDING*largest;
    const Vector3Dd margins(margin, margin, margin);
    return AxisAlignedBoundingBox(
        Vector3Dd(boxes.get(6L*object), boxes.get(6L*object + 1), boxes.get(6L*object + 2)).subtract(margins),
        Vector3Dd(boxes.get(6L*object + 3), boxes.get(6L*object + 4), boxes.get(6L*object + 5)).add(margins));
}

static BOOLEAN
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
            const BOOLEAN isRepeated = side == 1 && child.equals(tree.getChild(node, 0));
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
    const ArrayList<double> &boxes): objectCount((int)(boxes.size()/6))
{
    const int listCount = numberLists(tree);
    int i;
    for ( i = 0; i <= listCount; i++ ) {
        firstOfList.add(0L);
    }

    // Each object with each one of its lists, by object
    ArrayList<int> foundLists;
    ArrayList<int> foundObjects;
    ArrayList<int> pendingNodes;
    const BinarySpacePartitionElement root = tree.getRoot();
    for ( i = 0; i < objectCount; i++ ) {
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
    long k;
    for ( k = 0; k < foundLists.size(); k++ ) {
        const int end = foundLists.get(k) + 1;
        firstOfList.set(end, firstOfList.get(end) + 1);
        objects.add(0);
    }
    ArrayList<long> next(listCount);
    for ( i = 0; i < listCount; i++ ) {
        firstOfList.set(i + 1, firstOfList.get(i + 1) + firstOfList.get(i));
        next.add(firstOfList.get(i));
    }
    for ( k = 0; k < foundLists.size(); k++ ) {
        const int list = foundLists.get(k);
        objects.set(next.get(list), foundObjects.get(k));
        next.set(list, next.get(list) + 1);
    }
}
