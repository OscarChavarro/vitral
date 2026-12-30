#ifndef __JAVA_CLASS_NOT_FOUND_EXCEPTION__
#define __JAVA_CLASS_NOT_FOUND_EXCEPTION__

#include "java/lang/ReflectiveOperationException.h"

namespace java {

/**
Emulation of `java.lang.ClassNotFoundException`: `ClassLoader.loadClass` does
not know the class. The message is its name.
*/
class ClassNotFoundException : public ReflectiveOperationException {
  public:
    ClassNotFoundException() : ReflectiveOperationException() {}
    explicit ClassNotFoundException(const String &message) : ReflectiveOperationException(message) {}
    virtual ~ClassNotFoundException() {}
};

}

#endif
