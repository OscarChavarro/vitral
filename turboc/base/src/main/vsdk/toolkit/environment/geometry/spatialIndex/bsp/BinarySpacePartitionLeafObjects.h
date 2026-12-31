#ifndef __BSP_LEAF_OBJECTS__
#define __BSP_LEAF_OBJECTS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"

/**
The objects of a scene that are in each leaf of a `BinarySpacePartitionTree`: a
list for each leaf, with the indices of the objects whose boxes touch it. What
an object is, only the program knows.

An object is in all the leaves that its box touches. The lists are in increasing
order. An empty box is in no leaf. Only the first tree is used.

A leaf that several nodes share, as one for all the solid space, is not one place
but several: each of its nodes has a list of its own, and the one of the leaf is
that of its parent, as in `BinarySpacePartitionCell`.

The lists do not change: when the objects move, the program makes new ones over
the same tree.
Immutable value.

C++ port note: the places in the lists are `long`, as `int` has 16 bits in Turbo
C++ 3.0 and an object can be in many lists.
*/
class BinarySpacePartitionLeafObjects {
  private:
    int objectCount;
    // The objects of all the lists, one list after another, and where each one starts
    ArrayList<int> objects;
    ArrayList<long> firstOfList;
    // The list of each side of each node, or `NO_LIST` if there is a node there
    ArrayList<int> listOfSide;

    int numberLists(const BinarySpacePartitionTree &tree);

  public:
    enum { NO_LIST = -1 };

    /**
    @param boxes six values for each object: its minimum x, y, z and its maximum
    x, y, z, as in the other spatial indices
    */
    BinarySpacePartitionLeafObjects(const BinarySpacePartitionTree &tree, const ArrayList<double> &boxes);

    int getObjectCount() const { return objectCount; }
    /**
    The list of the leaf at a side of a node: the index of the leaf, or another
    number if the parent of the leaf is another node; `NO_LIST` if it is a node
    @param side 0 for the front of its plane, 1 for its back
    */
    int getList(int node, int side) const { return listOfSide.get(2L*node + side); }
    /** How many objects are in a list. The one of a leaf has the index of the leaf */
    int getCount(int list) const { return (int)(firstOfList.get(list + 1) - firstOfList.get(list)); }
    /** @param position from 0 to `getCount(list) - 1` */
    int getObject(int list, int position) const { return objects.get(firstOfList.get(list) + position); }
};

#endif
