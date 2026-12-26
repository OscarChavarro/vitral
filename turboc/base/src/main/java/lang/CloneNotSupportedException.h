#ifndef __CLONE_NOT_SUPPORTED_EXCEP__
#define __CLONE_NOT_SUPPORTED_EXCEP__

#include "java/lang/Exception.h"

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

#endif
