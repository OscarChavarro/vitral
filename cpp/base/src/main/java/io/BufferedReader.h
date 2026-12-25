#ifndef __BUFFERED_READER__
#define __BUFFERED_READER__

#include "java/io/Reader.h"
#include "java/lang/String.h"

namespace java {

/**
C++ port of `java.io.BufferedReader`. The wrapped reader is not owned.
*/
class BufferedReader : public Reader {
  private:
    /// BORROW: reader of the caller; must outlive this one, which closes it but never deletes it.
    Reader *inRef;
    char buffer[4096];
    int position;
    int count;
    /// A line ended by "\r": a "\n" following it is not a new line
    bool skipLF;

    bool
    fill();

  public:
    /// BORROW: `inRef`: reader of the caller; must outlive this one, which closes it but never
    /// deletes it.
    explicit BufferedReader(Reader *inRef);

    int
    read() override;

    /// BORROW: `outBufferRef`: valid during the call; never deleted here.
    int
    read(char *outBufferRef, int offset, int length) override;

    /**
    Reads a line, ended by "\n", "\r" or "\r\n" (not included in it).
    @param outLine the line read (a `String` can not be null in C++)
    @return false at the end of the stream, when Java returns null
    */
    bool
    readLine(java::String &outLine);

    /**
    Closes the wrapped reader.
    */
    void
    close() override;
};

}

#endif
