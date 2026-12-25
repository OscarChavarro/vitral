#ifndef __CONCURRENT_MODIFICATION_EX__
#define __CONCURRENT_MODIFICATION_EX__

#include "java/lang/RuntimeException.h"

/**
Emulation of `java.util.ConcurrentModificationException`.
*/
class ConcurrentModificationException : public RuntimeException {
  public:
    ConcurrentModificationException() : RuntimeException() {}
    ConcurrentModificationException(const String &message) :
        RuntimeException(message) {}
    virtual ~ConcurrentModificationException() {}
};

#endif
