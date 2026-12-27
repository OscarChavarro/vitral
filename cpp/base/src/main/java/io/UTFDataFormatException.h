#ifndef __JAVA_UTFDATA_FORMAT_EXCEPTION__
#define __JAVA_UTFDATA_FORMAT_EXCEPTION__

#include "java/io/IOException.h"

namespace java {

/**
Emulation of `java.io.UTFDataFormatException`: a text is not in the modified
UTF-8 of `DataInput`, or is too long for it.
*/
class UTFDataFormatException : public IOException {
  public:
    UTFDataFormatException() : IOException() {}
    explicit UTFDataFormatException(const String &message) : IOException(message) {}
    virtual ~UTFDataFormatException() {}
};

}

#endif
