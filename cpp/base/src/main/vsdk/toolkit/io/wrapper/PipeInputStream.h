#ifndef __PIPE_INPUT_STREAM__
#define __PIPE_INPUT_STREAM__


#include "java/io/InputStream.h"
#include "java/lang/Process.h"
class PipeInputStream : public java::InputStream {
  private:
    /// OWN: deleted in `close`, called by the destructor.
    java::Process *process;

    PipeInputStream(const PipeInputStream &);
    PipeInputStream &operator=(const PipeInputStream &);

  public:
    /// BORROW: `commandRef`: valid during the call; never deleted here.
    explicit PipeInputStream(const char *commandRef);
    ~PipeInputStream() override;

    bool
    isOpen() const;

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

#endif
