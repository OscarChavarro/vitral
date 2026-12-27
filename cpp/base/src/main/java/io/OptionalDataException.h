#ifndef __JAVA_OPTIONAL_DATA_EXCEPTION__
#define __JAVA_OPTIONAL_DATA_EXCEPTION__

#include "java/io/ObjectStreamException.h"

namespace java {

/**
Emulation of `java.io.OptionalDataException`: there are primitive values where
an object was asked for.

C++ port note: the public fields `length` and `eof` of Java are read with
methods.
*/
class OptionalDataException : public ObjectStreamException {
  private:
    int length;
    bool eof;

  public:
    explicit OptionalDataException(int length) : ObjectStreamException(), length(length), eof(false) {}
    explicit OptionalDataException(bool eof) : ObjectStreamException(), length(0), eof(eof) {}
    virtual ~OptionalDataException() {}

    /** @return the bytes of primitive values that can be read now */
    int getLength() const { return length; }
    /** @return whether there is no more data in this part of the stream */
    bool isEof() const { return eof; }
};

}

#endif
