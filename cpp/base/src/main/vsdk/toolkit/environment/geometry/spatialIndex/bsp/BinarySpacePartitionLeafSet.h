#ifndef __BINARY_SPACE_PARTITION_LEAF_SET__
#define __BINARY_SPACE_PARTITION_LEAF_SET__

#include "java/util/ArrayList.txx"

/**
A set of leaves of a `BinarySpacePartitionTree`, with one bit for each leaf: the
bit i % 32 of the word i / 32 is the leaf i.
*/
class BinarySpacePartitionLeafSet final {
  private:
    int leafCount;
    java::ArrayList<int> words;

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
    bool contains(int leaf) const {
        return leaf >= 0 && leaf < leafCount && ((words.get(leaf >> 5) >> (leaf & 31)) & 1) != 0;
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
    bool containsAll(const BinarySpacePartitionLeafSet &other) const;
};

#endif
