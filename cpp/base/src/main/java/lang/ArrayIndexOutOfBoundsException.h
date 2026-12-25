#ifndef __JAVA_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION__
#define __JAVA_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION__

#include "java/lang/IndexOutOfBoundsException.h"

namespace java {

/**
Emulation of `java.lang.ArrayIndexOutOfBoundsException`.
*/
class ArrayIndexOutOfBoundsException : public IndexOutOfBoundsException {
  public:
    ArrayIndexOutOfBoundsException() : IndexOutOfBoundsException() {}
    explicit ArrayIndexOutOfBoundsException(const String &message) :
        IndexOutOfBoundsException(message) {}
    virtual ~ArrayIndexOutOfBoundsException() {}
};

}

#endif
