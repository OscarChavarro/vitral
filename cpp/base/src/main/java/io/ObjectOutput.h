#ifndef __JAVA_OBJECT_OUTPUT__
#define __JAVA_OBJECT_OUTPUT__

#include "java/io/DataOutput.h"
#include "java/lang/AutoCloseable.h"
#include "java/lang/Object.h"

namespace java {

/**
Emulation of `java.io.ObjectOutput`: a `DataOutput` that also writes objects.

C++ port note: a `String` is not an `Object` here, so it has a method of its own.
*/
class ObjectOutput : public DataOutput, public AutoCloseable {
  public:
    virtual void
    writeObject(const String &text) = 0;

    /// BORROW: `objectRef`: may be null; valid during the call; never deleted here.
    virtual void
    writeObject(const Object *objectRef) = 0;

    virtual void
    flush() = 0;
};

}

#endif
