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
    /// BORROW: stream of the caller; must outlive this object; never deleted here.
    InputStream &source;

  public:
    explicit InputStreamReader(InputStream &source);
    ~InputStreamReader();

    int
    read();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(char *bufferRef, int offset, int length);

    void
    close();
};


#endif
