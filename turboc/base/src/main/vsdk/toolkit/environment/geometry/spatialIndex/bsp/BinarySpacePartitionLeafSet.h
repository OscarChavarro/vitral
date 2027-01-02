#ifndef __BSP_LEAF_SET__
#define __BSP_LEAF_SET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

/**
A set of leaves of a `BinarySpacePartitionTree`, with one bit for each leaf: the
bit i % 32 of the word i / 32 is the leaf i.

C++ port note: the words are `unsigned long`, as `int` has 16 bits in Turbo
C++ 3.0. Only their 32 lowest bits are used.
*/
class BinarySpacePartitionLeafSet {
  private:
    int leafCount;
    ArrayList<unsigned long> words;

    void checkLeafCount(const BinarySpacePartitionLeafSet &other) const;

  public:
    // A set that cannot have any leaf
    BinarySpacePartitionLeafSet(): leafCount(0) {}
    /** An empty set of the leaves from 0 to `leafCount` - 1 */
    explicit BinarySpacePartitionLeafSet(int leafCount);

    /** The leaves that can be in the set */
    int getLeafCount() const { return leafCount; }

    /** The leaves that are in the set */
    int getCount() const;
    /** False also for the leaves that cannot be in the set */
    BOOLEAN contains(int leaf) const {
        return leaf >= 0 && leaf < leafCount && ((words.get(leaf >> 5) >> (leaf & 31)) & 1UL) != 0;
    }
    /** @throws IndexOutOfBoundsException if the leaf cannot be in the set */
    void add(int leaf);
    /** @throws IllegalArgumentException if the other set is of another number of leaves */
    void addAll(const BinarySpacePartitionLeafSet &other);
    /**
    Leaves only what is also in the other set
    @throws IllegalArgumentException if the other set is of another number of leaves
    */
    void retainAll(const BinarySpacePartitionLeafSet &other);
    /** @throws IllegalArgumentException if the other set is of another number of leaves */
    BOOLEAN containsAll(const BinarySpacePartitionLeafSet &other) const;
};

#endif
