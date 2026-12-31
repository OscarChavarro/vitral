#ifndef __BINARY_SPACE_PARTITION_ELEMENT__
#define __BINARY_SPACE_PARTITION_ELEMENT__

#include "java/lang/Integer.h"

/**
An element of a `BinarySpacePartitionTree`: one of its nodes or one of its
leaves, by its index among those of its kind, or none. It is how a program
names a part of the tree when it asks something about it.
Immutable value.
*/
class BinarySpacePartitionElement final {
  private:
    static constexpr int NONE = java::Integer::MIN_VALUE;

    // The index of a node, -1 minus the index of a leaf, or `NONE`
    int code;

    explicit constexpr BinarySpacePartitionElement(int code): code(code) {}

  public:
    /** No element */
    constexpr BinarySpacePartitionElement(): code(NONE) {}

    static constexpr BinarySpacePartitionElement ofNode(int index) { return BinarySpacePartitionElement(index); }
    static constexpr BinarySpacePartitionElement ofLeaf(int index) { return BinarySpacePartitionElement(-1 - index); }

    constexpr bool isNone() const { return code == NONE; }
    constexpr bool isNode() const { return code >= 0; }
    constexpr bool isLeaf() const { return code < 0 && code != NONE; }
    /** The index among the nodes or among the leaves; it has no meaning for no element */
    constexpr int getIndex() const { return code >= 0 ? code : -1 - code; }

    constexpr bool equals(const BinarySpacePartitionElement &other) const { return code == other.code; }
};

#endif
