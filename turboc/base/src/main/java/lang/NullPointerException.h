#ifndef __NULL_POINTER_EXCEPTION__
#define __NULL_POINTER_EXCEPTION__

#include "java/lang/RuntimeException.h"

/**
Emulation of `java.lang.NullPointerException`.
*/
class NullPointerException : public RuntimeException {
  public:
    NullPointerException() : RuntimeException() {}
    NullPointerException(const String &message) :
        RuntimeException(message) {}
    virtual ~NullPointerException() {}
};

#endif
