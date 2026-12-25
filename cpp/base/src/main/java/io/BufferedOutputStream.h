#ifndef __BUFFERED_OUTPUT_STREAM__
#define __BUFFERED_OUTPUT_STREAM__

#include "java/io/File.h"
#include "java/io/OutputStream.h"
namespace java {

class BufferedOutputStream : public OutputStream {
  protected:
    /// BORROW: stream of the caller; must outlive this one, which closes it but never deletes it;
    /// null once closed.
    OutputStream *outputStreamRef;

  public:
    /// BORROW: `outputStreamRef`: stream of the caller; must outlive this one, which closes it but
    /// never deletes it.
    explicit BufferedOutputStream(OutputStream *outputStreamRef = nullptr);
    ~BufferedOutputStream() override;

    void
    write(int value) override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length) override;

    void
    flush() override;

    void
    close() override;

    void
    dispose() override;
};

}

#endif
