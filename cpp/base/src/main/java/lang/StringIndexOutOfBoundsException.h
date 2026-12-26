#ifndef __JAVA_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION__
#define __JAVA_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION__

#include "java/lang/IndexOutOfBoundsException.h"

namespace java {

/**
Emulation of `java.lang.StringIndexOutOfBoundsException`: an index or a range
is not in a text.
*/
class StringIndexOutOfBoundsException : public IndexOutOfBoundsException {
  public:
    StringIndexOutOfBoundsException() : IndexOutOfBoundsException() {}
    explicit StringIndexOutOfBoundsException(const String &message) : IndexOutOfBoundsException(message) {}
    explicit StringIndexOutOfBoundsException(int index) :
        IndexOutOfBoundsException(String("String index out of range: ") + String::valueOf(index)) {}
    virtual ~StringIndexOutOfBoundsException() {}
};

}

#endif
