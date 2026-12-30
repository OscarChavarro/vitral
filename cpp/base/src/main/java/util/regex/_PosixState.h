#ifndef __JAVA_POSIX_STATE__
#define __JAVA_POSIX_STATE__

#include "java/util/regex/_PosixNodeType.h"

namespace java {
namespace util {
namespace regex {

/**
A state of the automaton of an expression. It refers to the states that follow
it by index, or with `NONE`.
*/
class _PosixState final {
  public:
    enum { NONE = -1 };

  private:
    _PosixNodeType nodeType;
    int value;
    bool optional;
    int next;
    int otherNext;

  public:
    _PosixState() : nodeType(_PosixNodeType::End), value(0), optional(false), next(NONE), otherNext(NONE) {}
    _PosixState(_PosixNodeType nodeType, int value, bool isOptional) :
        nodeType(nodeType), value(value), optional(isOptional), next(NONE), otherNext(NONE)
    {
    }

    _PosixNodeType getNodeType() const { return nodeType; }

    /**
    @return the same as the one of its node (see `_PosixNode::getValue`)
    */
    int getValue() const { return value; }
    bool isOptional() const { return optional; }

    /**
    @return the preferred state that follows this one
    */
    int getNext() const { return next; }
    void setNext(int index) { next = index; }

    /**
    @return the second state that follows this one: only the ones that take no
    characters have it
    */
    int getOtherNext() const { return otherNext; }
    void setOtherNext(int index) { otherNext = index; }
};

}
}
}

#endif
