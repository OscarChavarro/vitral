#ifndef __JAVA_OBJECT_STREAM_EXCEPTION__
#define __JAVA_OBJECT_STREAM_EXCEPTION__

#include "java/io/IOException.h"

namespace java {

/**
Emulation of `java.io.ObjectStreamException`: the problems of the object streams.
*/
class ObjectStreamException : public IOException {
  public:
    ObjectStreamException() : IOException() {}
    explicit ObjectStreamException(const String &message) : IOException(message) {}
    virtual ~ObjectStreamException() {}
};

}

#endif
