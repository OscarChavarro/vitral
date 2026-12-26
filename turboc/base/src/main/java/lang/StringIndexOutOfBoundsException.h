#ifndef __STRING_INDEX_OUT_OF_BOUNDS__
#define __STRING_INDEX_OUT_OF_BOUNDS__

#include "java/lang/IndexOutOfBoundsException.h"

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

#endif
