#ifndef __JAVA_CLASS_NOT_FOUND_EXCEPTION__
#define __JAVA_CLASS_NOT_FOUND_EXCEPTION__

#include "java/lang/Exception.h"

namespace java {

/**
Emulation of `java.lang.ClassNotFoundException`: `ClassLoader.loadClass` does
not know the class. The message is its name.
*/
class ClassNotFoundException : public Exception {
  public:
    ClassNotFoundException() : Exception() {}
    explicit ClassNotFoundException(const String &message) : Exception(message) {}
    virtual ~ClassNotFoundException() {}
};

}

#endif
