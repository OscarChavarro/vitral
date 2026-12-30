#ifndef __JAVA_INTERRUPTED_IO_EXCEPTION__
#define __JAVA_INTERRUPTED_IO_EXCEPTION__

#include "java/io/IOException.h"

namespace java {

/**
Emulation of `java.io.InterruptedIOException`: an input or output operation
ended before it was complete.
C++ port note: the public field `bytesTransferred` of Java, which nothing
sets, does not exist.
*/
class InterruptedIOException : public IOException {
  public:
    InterruptedIOException() : IOException() {}
    explicit InterruptedIOException(const String &message) : IOException(message) {}
    virtual ~InterruptedIOException() {}
};

}

#endif
