#ifndef __REFLECTIVE_OPERATION_EXC__
#define __REFLECTIVE_OPERATION_EXC__

#include "java/lang/Exception.h"

/**
Emulation of `java.lang.ReflectiveOperationException`, base of the errors of
the operations on classes and their members.
*/
class ReflectiveOperationException : public Exception {
  public:
    ReflectiveOperationException() : Exception() {}
    explicit ReflectiveOperationException(const String &message) : Exception(message) {}
    virtual ~ReflectiveOperationException() {}
};

#endif
