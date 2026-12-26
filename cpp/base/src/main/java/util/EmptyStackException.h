#ifndef __JAVA_EMPTY_STACK_EXCEPTION__
#define __JAVA_EMPTY_STACK_EXCEPTION__

#include "java/lang/RuntimeException.h"

namespace java {

/**
Emulation of `java.util.EmptyStackException`: `Stack.pop` or `Stack.peek` of an
empty stack.
*/
class EmptyStackException : public RuntimeException {
  public:
    EmptyStackException() : RuntimeException() {}
    virtual ~EmptyStackException() {}
};

}

#endif
