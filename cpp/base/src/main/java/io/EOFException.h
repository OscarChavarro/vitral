#ifndef __JAVA_EOF_EXCEPTION__
#define __JAVA_EOF_EXCEPTION__

#include "java/io/IOException.h"

namespace java {

/**
Emulation of `java.io.EOFException`: the end of a file or of a stream was
reached where more bytes were needed.
*/
class EOFException : public IOException {
  public:
    EOFException() : IOException() {}
    explicit EOFException(const String &message) : IOException(message) {}
    virtual ~EOFException() {}
};

}

#endif
