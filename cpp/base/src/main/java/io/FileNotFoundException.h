#ifndef __JAVA_FILE_NOT_FOUND_EXCEPTION__
#define __JAVA_FILE_NOT_FOUND_EXCEPTION__

#include "java/io/IOException.h"

namespace java {

/**
Emulation of `java.io.FileNotFoundException`: a file could not be opened.
*/
class FileNotFoundException : public IOException {
  public:
    FileNotFoundException() : IOException() {}
    explicit FileNotFoundException(const String &message) : IOException(message) {}
    virtual ~FileNotFoundException() {}
};

}

#endif
