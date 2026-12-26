#ifndef __NEGATIVE_ARRAY_SIZE_EXCEP__
#define __NEGATIVE_ARRAY_SIZE_EXCEP__

#include "java/lang/RuntimeException.h"

/**
Emulation of `java.lang.NegativeArraySizeException`: an array was made with a
negative size, which is the message.

C++ port note: `new T[n]` does not throw it.
*/
class NegativeArraySizeException : public RuntimeException {
  public:
    NegativeArraySizeException() : RuntimeException() {}
    explicit NegativeArraySizeException(const String &message) : RuntimeException(message) {}
    virtual ~NegativeArraySizeException() {}
};

#endif
