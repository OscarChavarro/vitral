#ifndef __UTF_DATA_FORMAT_EXCEPTION__
#define __UTF_DATA_FORMAT_EXCEPTION__

#include "java/io/IOException.h"

/**
Emulation of `java.io.UTFDataFormatException`: a text is not in the modified
UTF-8 of `DataInputStream`, or is too long for it.
*/
class UTFDataFormatException : public IOException {
  public:
    UTFDataFormatException() : IOException() {}
    explicit UTFDataFormatException(const String &message) : IOException(message) {}
    virtual ~UTFDataFormatException() {}
};

#endif
