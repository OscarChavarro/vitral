#ifndef __BSP_ELEMENT__
#define __BSP_ELEMENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Integer.h"

/**
An element of a `BinarySpacePartitionTree`: one of its nodes or one of its
leaves, by its index among those of its kind, or none. It is how a program
names a part of the tree when it asks something about it.
Immutable value.
*/
class BinarySpacePartitionElement {
  private:
    // The index of a node, -1 minus the index of a leaf, or
    // `Integer::MIN_VALUE` for no element
    int code;

    explicit BinarySpacePartitionElement(int code): code(code) {}

  public:
    /** No element */
    BinarySpacePartitionElement(): code(Integer::MIN_VALUE) {}

    static BinarySpacePartitionElement ofNode(int index) { return BinarySpacePartitionElement(index); }
    static BinarySpacePartitionElement ofLeaf(int index) { return BinarySpacePartitionElement(-1 - index); }

    BOOLEAN isNone() const { return code == Integer::MIN_VALUE; }
    BOOLEAN isNode() const { return code >= 0; }
    BOOLEAN isLeaf() const { return code < 0 && code != Integer::MIN_VALUE; }
    /** The index among the nodes or among the leaves; it has no meaning for no element */
    int getIndex() const { return code >= 0 ? code : -1 - code; }

    BOOLEAN equals(const BinarySpacePartitionElement &other) const { return code == other.code; }
};

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const BinarySpacePartitionElement &a, const BinarySpacePartitionElement &b)
{
    return a.equals(b);
}

#endif
