#ifndef __JAVA_CLONE_NOT_SUPPORTED_EXCEPTION__
#define __JAVA_CLONE_NOT_SUPPORTED_EXCEPTION__

#include "java/lang/Exception.h"

namespace java {

/**
Emulation of `java.lang.CloneNotSupportedException`: the class of the object
is not `Cloneable`.
*/
class CloneNotSupportedException : public Exception {
  public:
    CloneNotSupportedException() : Exception() {}
    explicit CloneNotSupportedException(const String &message) : Exception(message) {}
    virtual ~CloneNotSupportedException() {}
};

}

#endif
