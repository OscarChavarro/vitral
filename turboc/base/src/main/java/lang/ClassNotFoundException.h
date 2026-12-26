#ifndef __CLASS_NOT_FOUND_EXCEPTION__
#define __CLASS_NOT_FOUND_EXCEPTION__

#include "java/lang/Exception.h"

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

#endif
