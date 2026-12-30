#ifndef __JAVA_POSIX_NODE__
#define __JAVA_POSIX_NODE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/regex/_PosixNodeType.h"

/**
A node of the tree of an expression. It refers to other nodes by index, or with
`NONE`.
*/
class _PosixNode {
  public:
    enum { NONE = -1 };

  private:
    _PosixNodeType::Value nodeType;
    int value;
    BOOLEAN optional;
    int left;
    int right;

  public:
    _PosixNode() : nodeType(_PosixNodeType::End), value(0), optional(FALSE), left(NONE), right(NONE) {}
    _PosixNode(_PosixNodeType::Value nodeType, int value, int left, int right) :
        nodeType(nodeType), value(value), optional(FALSE), left(left), right(right)
    {
    }

    _PosixNodeType::Value getNodeType() const { return nodeType; }

    /**
    @return the index of the set of a `Character`, the `_Anchor` of an `Anchor`,
    or the number of the group, from 1, of the types that have one
    */
    int getValue() const { return value; }

    /**
    @return true for a group that can be left out
    */
    BOOLEAN isOptional() const { return optional; }
    void setOptional(BOOLEAN isOptional) { optional = isOptional; }
    int getLeft() const { return left; }
    int getRight() const { return right; }
};

#endif
