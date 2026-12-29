#ifndef __JAVA_DATA_FORMAT_EXCEPTION__
#define __JAVA_DATA_FORMAT_EXCEPTION__

#include "java/lang/Exception.h"

namespace java {

/**
Emulation of `java.util.zip.DataFormatException`: compressed data that are
damaged, or that are not in the format of the reader.
*/
class DataFormatException : public Exception {
  public:
    DataFormatException() : Exception() {}
    explicit DataFormatException(const String &message) : Exception(message) {}
    virtual ~DataFormatException() {}
};

}

#endif
