#ifndef __FILE_READER__
#define __FILE_READER__

#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/Reader.h"
namespace java {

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
    ~FileReader() override;

    int
    read() override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(char *bufferRef, int offset, int length) override;

    void
    close() override;
};

}

#endif
