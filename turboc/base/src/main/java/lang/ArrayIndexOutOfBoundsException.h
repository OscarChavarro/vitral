#ifndef __ARRAY_INDEX_OUT_OF_BOUNDS__
#define __ARRAY_INDEX_OUT_OF_BOUNDS__

#include "java/lang/IndexOutOfBoundsException.h"

/**
Emulation of `java.lang.ArrayIndexOutOfBoundsException`.
*/
class ArrayIndexOutOfBoundsException : public IndexOutOfBoundsException {
  public:
    ArrayIndexOutOfBoundsException() : IndexOutOfBoundsException() {}
    ArrayIndexOutOfBoundsException(const String &message) :
        IndexOutOfBoundsException(message) {}
    virtual ~ArrayIndexOutOfBoundsException() {}
};

#endif
