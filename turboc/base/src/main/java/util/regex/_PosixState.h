#ifndef __JAVA_POSIX_STATE__
#define __JAVA_POSIX_STATE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/regex/_PosixNodeType.h"

/**
A state of the automaton of an expression. It refers to the states that follow
it by index, or with `NONE`.
*/
class _PosixState {
  public:
    enum { NONE = -1 };

  private:
    _PosixNodeType::Value nodeType;
    int value;
    BOOLEAN optional;
    int next;
    int otherNext;

  public:
    _PosixState() : nodeType(_PosixNodeType::End), value(0), optional(FALSE), next(NONE), otherNext(NONE) {}
    _PosixState(_PosixNodeType::Value nodeType, int value, BOOLEAN isOptional) :
        nodeType(nodeType), value(value), optional(isOptional), next(NONE), otherNext(NONE)
    {
    }

    _PosixNodeType::Value getNodeType() const { return nodeType; }

    /**
    @return the same as the one of its node (see `_PosixNode::getValue`)
    */
    int getValue() const { return value; }
    BOOLEAN isOptional() const { return optional; }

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

#endif
