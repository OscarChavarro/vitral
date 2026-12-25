#ifndef __MGF_TOKEN_VALIDATOR__
#define __MGF_TOKEN_VALIDATOR__

#include "java/lang/String.h"

class _MgfTokenValidator {
  private:
    static bool isAsciiCode(int value);
    static bool isAsciiGraph(int value);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    /// BORROW (return): position inside the text given; null when it is not a number.
    static const char *skipInt(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    /// BORROW (return): position inside the text given; null when it is not a number.
    static const char *skipFloat(const char *textRef);

  public:
    /// BORROW: `textRef`, `delimitersRef`: valid during the call; never deleted here.
    static bool isIntDelimited(const char *textRef, const char *delimitersRef);
    /// BORROW: `textRef`, `delimitersRef`: valid during the call; never deleted here.
    static bool isFloatDelimited(const char *textRef, const char *delimitersRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static bool isFloat(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static bool isInt(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static bool isName(const char *textRef);
    static bool isFloat(const java::String &text);
    static bool isInt(const java::String &text);
    static bool isName(const java::String &text);
};

#endif
