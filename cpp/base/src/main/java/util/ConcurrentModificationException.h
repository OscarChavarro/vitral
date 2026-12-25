#ifndef __JAVA_CONCURRENT_MODIFICATION_EXCEPTION__
#define __JAVA_CONCURRENT_MODIFICATION_EXCEPTION__

#include "java/lang/RuntimeException.h"

namespace java {

/**
Emulation of `java.util.ConcurrentModificationException`.
*/
class ConcurrentModificationException : public RuntimeException {
  public:
    ConcurrentModificationException() : RuntimeException() {}
    explicit ConcurrentModificationException(const String &message) : RuntimeException(message) {}
    virtual ~ConcurrentModificationException() {}
};

}

#endif
