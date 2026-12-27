#ifndef __JAVA_STREAM_CORRUPTED_EXCEPTION__
#define __JAVA_STREAM_CORRUPTED_EXCEPTION__

#include "java/io/ObjectStreamException.h"

namespace java {

/**
Emulation of `java.io.StreamCorruptedException`: the control information of an
object stream is wrong.
*/
class StreamCorruptedException : public ObjectStreamException {
  public:
    StreamCorruptedException() : ObjectStreamException() {}
    explicit StreamCorruptedException(const String &message) : ObjectStreamException(message) {}
    virtual ~StreamCorruptedException() {}
};

}

#endif
