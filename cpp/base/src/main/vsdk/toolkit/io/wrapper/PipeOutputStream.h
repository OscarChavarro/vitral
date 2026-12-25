#ifndef __PIPE_OUTPUT_STREAM__
#define __PIPE_OUTPUT_STREAM__


#include "java/io/OutputStream.h"
#include "java/lang/Process.h"
class PipeOutputStream : public java::OutputStream {
  private:
    /// OWN: deleted in `close`, called by the destructor.
    java::Process *process;

    PipeOutputStream(const PipeOutputStream &);
    PipeOutputStream &operator=(const PipeOutputStream &);

  public:
    /// BORROW: `commandRef`: valid during the call; never deleted here.
    explicit PipeOutputStream(const char *commandRef);
    ~PipeOutputStream() override;

    bool
    isOpen() const;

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

#endif
