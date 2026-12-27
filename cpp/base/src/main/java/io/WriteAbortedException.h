#ifndef __JAVA_WRITE_ABORTED_EXCEPTION__
#define __JAVA_WRITE_ABORTED_EXCEPTION__

#include "java/io/ObjectStreamException.h"

namespace java {

/**
Emulation of `java.io.WriteAbortedException`: the program that wrote the stream
failed while writing an object. Its exception is not read.
*/
class WriteAbortedException : public ObjectStreamException {
  public:
    WriteAbortedException() : ObjectStreamException() {}
    explicit WriteAbortedException(const String &message) : ObjectStreamException(message) {}
    virtual ~WriteAbortedException() {}
};

}

#endif
