#ifndef __INPUT_STREAM_READER__
#define __INPUT_STREAM_READER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/io/Reader.h"

/**
Wraps an InputStream converting bytes to chars as ISO-8859-1 (enough for the
ASCII data of Vitral). Deviation from the JDK: the stream is NOT owned, the
caller keeps it alive and destroys it.
*/
class InputStreamReader : public Reader {
  private:
    InputStream &source;

  public:
    explicit InputStreamReader(InputStream &source);
    ~InputStreamReader();

    int
    read();

    int
    read(char *buffer, int offset, int length);

    void
    close();
};


#endif
