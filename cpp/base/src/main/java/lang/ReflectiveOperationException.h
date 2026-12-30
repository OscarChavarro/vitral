#ifndef __JAVA_REFLECTIVE_OPERATION_EXCEPTION__
#define __JAVA_REFLECTIVE_OPERATION_EXCEPTION__

#include "java/lang/Exception.h"

namespace java {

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

}

#endif
