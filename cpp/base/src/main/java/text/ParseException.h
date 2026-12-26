#ifndef __JAVA_PARSE_EXCEPTION__
#define __JAVA_PARSE_EXCEPTION__

#include "java/lang/Exception.h"

namespace java {

/**
Emulation of `java.text.ParseException`: a text does not have the expected
format.
*/
class ParseException : public Exception {
  private:
    int errorOffset;

  public:
    ParseException(const String &message, int errorOffset) : Exception(message), errorOffset(errorOffset) {}
    virtual ~ParseException() {}

    /**
    @return the place of the text where the error is
    */
    int getErrorOffset() const { return errorOffset; }
};

}

#endif
