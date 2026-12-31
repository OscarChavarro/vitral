#ifndef __CHARACTER__
#define __CHARACTER__

#include "vsdk/toolkit/common/VSDK.h"


/**
Emulation of the static helpers of `java.lang.Character`, for the characters of
ISO-LATIN-1 (up to 0xFF): any other value, also a negative one, is in no
class. A table of all the letters of Unicode does not fit well in the 64 KB of
data of Turbo C++.
*/
class Character {
  public:
    static BOOLEAN isDigit(int value);
    /// As Java `Character.isSpace`: without the vertical tab
    static BOOLEAN isSpace(int value);
    static BOOLEAN isLetter(int value);
};


#endif
