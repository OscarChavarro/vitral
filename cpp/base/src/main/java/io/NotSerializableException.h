#ifndef __JAVA_NOT_SERIALIZABLE_EXCEPTION__
#define __JAVA_NOT_SERIALIZABLE_EXCEPTION__

#include "java/io/ObjectStreamException.h"

namespace java {

/**
Emulation of `java.io.NotSerializableException`: the object can not be written.
The message is the name of its class.
*/
class NotSerializableException : public ObjectStreamException {
  public:
    NotSerializableException() : ObjectStreamException() {}
    explicit NotSerializableException(const String &message) : ObjectStreamException(message) {}
    virtual ~NotSerializableException() {}
};

}

#endif
