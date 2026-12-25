#ifndef __FILE_READER__
#define __FILE_READER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/Reader.h"

/**
Reads a file as ISO-8859-1 chars. Unlike the JDK, an unreadable file does not
throw: read() just returns -1 (same convention as FileInputStream).
*/
class FileReader : public Reader {
  private:
    FileInputStream stream;

  public:
    explicit FileReader(const File &file);
    /// BORROW: `pathRef`: valid during the call; never deleted here.
    explicit FileReader(const char *pathRef);
    ~FileReader();

    int
    read();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(char *bufferRef, int offset, int length);

    void
    close();
};


#endif
