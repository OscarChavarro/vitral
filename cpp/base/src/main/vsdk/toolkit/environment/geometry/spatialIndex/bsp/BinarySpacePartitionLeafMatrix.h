#ifndef __BINARY_SPACE_PARTITION_LEAF_MATRIX__
#define __BINARY_SPACE_PARTITION_LEAF_MATRIX__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"

/**
A relation between the leaves of a `BinarySpacePartitionTree`: a row for each
leaf, with the set of the leaves that it is related to. Which relation it is (what can be
seen from a leaf, or what can be reached from it) belongs to the program that
fills it. It can have no symmetry.
*/
class BinarySpacePartitionLeafMatrix final {
  private:
    java::ArrayList<BinarySpacePartitionLeafSet> rows;

  public:
    /** Without any relation between the `leafCount` leaves */
    explicit BinarySpacePartitionLeafMatrix(int leafCount);

    int getLeafCount() const { return (int)rows.size(); }

    const BinarySpacePartitionLeafSet &getRow(int leaf) const { return rows.get(leaf); }
    bool contains(int leaf, int other) const { return rows.get(leaf).contains(other); }
    /** @throws IndexOutOfBoundsException if one of the leaves does not exist */
    void add(int leaf, int other) { rows.get(leaf).add(other); }
};

#endif
