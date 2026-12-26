#ifndef __FILE_NOT_FOUND_EXCEPTION__
#define __FILE_NOT_FOUND_EXCEPTION__

#include "java/io/IOException.h"

/**
Emulation of `java.io.FileNotFoundException`: a file could not be opened.
*/
class FileNotFoundException : public IOException {
  public:
    FileNotFoundException() : IOException() {}
    explicit FileNotFoundException(const String &message) : IOException(message) {}
    virtual ~FileNotFoundException() {}
};

#endif
