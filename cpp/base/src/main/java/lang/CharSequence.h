#ifndef __JAVA_CHAR_SEQUENCE__
#define __JAVA_CHAR_SEQUENCE__

#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.lang.CharSequence`: a readable sequence of characters.

C++ port note: `String` does not implement it, so that it has no virtual
methods; it is the type of the subsequences.
*/
class CharSequence {
  public:
    virtual ~CharSequence() {}

    virtual int length() const = 0;
    virtual char charAt(int index) const = 0;

    /**
    @return the characters from `start` to `end` (not included)
    @throws StringIndexOutOfBoundsException when they are not in the sequence
    */
    virtual String subSequence(int start, int end) const = 0;

    virtual String toString() const = 0;
};

}

#endif
