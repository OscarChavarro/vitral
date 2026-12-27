#ifndef __JAVA_BLOCK_DATA_OUTPUT_STREAM__
#define __JAVA_BLOCK_DATA_OUTPUT_STREAM__

#include "java/io/OutputStream.h"

namespace java {

/**
The output of an `ObjectOutputStream` (internal to it, as its private
`BlockDataOutputStream` of the JDK): in block data mode, the bytes go in blocks of
at most 1024, each one with a header.
*/
class _BlockDataOutputStream : public OutputStream {
  private:
    static const int MAX_BLOCK_SIZE = 1024;

    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    OutputStream *outputRef;
    unsigned char buffer[MAX_BLOCK_SIZE];
    int position;
    bool blockDataMode;

    _BlockDataOutputStream(const _BlockDataOutputStream &other);
    _BlockDataOutputStream &operator=(const _BlockDataOutputStream &other);

  public:
    /// BORROW: `outputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit _BlockDataOutputStream(OutputStream *outputRef);
    ~_BlockDataOutputStream() override;

    /**
    @return the mode before the call
    */
    bool
    setBlockDataMode(bool newMode);

    void
    write(int value) override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length) override;

    /**
    Gives the kept bytes to the other stream, without flushing it.
    */
    void
    drain();

    void
    flush() override;

    void
    close() override;
};

}

#endif
