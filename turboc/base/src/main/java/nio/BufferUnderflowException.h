#ifndef __BUFFER_UNDERFLOW_EXCEPTION__
#define __BUFFER_UNDERFLOW_EXCEPTION__

#include "java/lang/RuntimeException.h"

/**
Emulation of `java.nio.BufferUnderflowException`: a relative get operation
reaches the limit of its buffer.
*/
class BufferUnderflowException : public RuntimeException {
  public:
    BufferUnderflowException() : RuntimeException() {}
    virtual ~BufferUnderflowException() {}
};

#endif
