#ifndef __JAVA_ZIP_EXCEPTION__
#define __JAVA_ZIP_EXCEPTION__

#include "java/io/IOException.h"

namespace java {

/**
Emulation of `java.util.zip.ZipException`: an error of the ZIP or GZIP format.
*/
class ZipException : public IOException {
  public:
    ZipException() : IOException() {}
    explicit ZipException(const String &message) : IOException(message) {}
    virtual ~ZipException() {}
};

}

#endif
