#ifndef __BUFFERED_INPUT_STREAM__
#define __BUFFERED_INPUT_STREAM__

#include "java/io/File.h"
#include "java/io/InputStream.h"
namespace java {

class BufferedInputStream : public InputStream {
  protected:
    /// BORROW: stream of the caller; must outlive this one, which closes it but never deletes it;
    /// null once closed.
    InputStream *inputStreamRef;

  public:
    /// BORROW: `inputStreamRef`: stream of the caller; must outlive this one, which closes it but
    /// never deletes it.
    explicit BufferedInputStream(InputStream *inputStreamRef = nullptr);
    ~BufferedInputStream() override;

    int
    read() override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length) override;

    void
    close() override;

    void
    dispose() override;
};

}

#endif
