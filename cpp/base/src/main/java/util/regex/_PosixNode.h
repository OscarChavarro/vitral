#ifndef __JAVA_POSIX_NODE__
#define __JAVA_POSIX_NODE__

#include "java/util/regex/_PosixNodeType.h"

namespace java {
namespace util {
namespace regex {

/**
A node of the tree of an expression. It refers to other nodes by index, or with
`NONE`.
*/
class _PosixNode final {
  public:
    enum { NONE = -1 };

  private:
    _PosixNodeType nodeType;
    int value;
    bool optional;
    int left;
    int right;

  public:
    _PosixNode() : nodeType(_PosixNodeType::End), value(0), optional(false), left(NONE), right(NONE) {}
    _PosixNode(_PosixNodeType nodeType, int value, int left, int right) :
        nodeType(nodeType), value(value), optional(false), left(left), right(right)
    {
    }

    _PosixNodeType getNodeType() const { return nodeType; }

    /**
    @return the index of the set of a `Character`, the `_Anchor` of an `Anchor`,
    or the number of the group, from 1, of the types that have one
    */
    int getValue() const { return value; }

    /**
    @return true for a group that can be left out
    */
    bool isOptional() const { return optional; }
    void setOptional(bool isOptional) { optional = isOptional; }
    int getLeft() const { return left; }
    int getRight() const { return right; }
};

}
}
}

#endif
