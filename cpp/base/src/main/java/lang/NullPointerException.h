#ifndef __JAVA_NULL_POINTER_EXCEPTION__
#define __JAVA_NULL_POINTER_EXCEPTION__

#include "java/lang/RuntimeException.h"

namespace java {

/**
Emulation of `java.lang.NullPointerException`.
*/
class NullPointerException : public RuntimeException {
  public:
    NullPointerException() : RuntimeException() {}
    explicit NullPointerException(const String &message) : RuntimeException(message) {}
    virtual ~NullPointerException() {}
};

}

#endif
