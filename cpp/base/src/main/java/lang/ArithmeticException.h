#ifndef __JAVA_ARITHMETIC_EXCEPTION__
#define __JAVA_ARITHMETIC_EXCEPTION__

#include "java/lang/RuntimeException.h"

namespace java {

/**
Emulation of `java.lang.ArithmeticException`.

C++ port note: a division of integers by zero does not throw it, it ends the
program.
*/
class ArithmeticException : public RuntimeException {
  public:
    ArithmeticException() : RuntimeException() {}
    explicit ArithmeticException(const String &message) : RuntimeException(message) {}
    virtual ~ArithmeticException() {}
};

}

#endif
