#ifndef __JAVA_OBJECT_INPUT__
#define __JAVA_OBJECT_INPUT__

#include "java/io/DataInput.h"
#include "java/lang/AutoCloseable.h"

namespace java {

/**
Emulation of `java.io.ObjectInput`: a `DataInput` that also reads objects.

C++ port note: the only objects are texts.
*/
class ObjectInput : public DataInput, public AutoCloseable {
  public:
    /**
    @return the text, or null when a null was written
    */
    /// OWN (return): new object, or null; the caller deletes it.
    virtual String *
    readObject() = 0;

    virtual int
    read() = 0;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual int
    read(unsigned char *bufferRef, int offset, int length) = 0;

    virtual long
    skip(long count) = 0;

    virtual int
    available() = 0;
};

}

#endif
