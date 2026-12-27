#ifndef __JAVA_BLOCK_DATA_INPUT_STREAM__
#define __JAVA_BLOCK_DATA_INPUT_STREAM__

#include "java/io/InputStream.h"

namespace java {

/**
The input of an `ObjectInputStream` (internal to it, as its private
`BlockDataInputStream` of the JDK): in block data mode, gives the bytes of the
blocks and ends where an object starts; else, gives every byte.
*/
class _BlockDataInputStream : public InputStream {
  private:
    static const int MAX_BLOCK_SIZE = 1024;
    static const int HEADER_BLOCKED = -2;

    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    InputStream *inputRef;
    int peeked; // The next byte of `inputRef`, or -1 when it was not read yet
    unsigned char buffer[MAX_BLOCK_SIZE];
    int position;
    int end; // Bytes in the buffer, or -1 at the end of the block data
    int unread; // Bytes of the block that are not in the buffer yet
    bool blockDataMode;
    bool resetFound;

    _BlockDataInputStream(const _BlockDataInputStream &other);
    _BlockDataInputStream &operator=(const _BlockDataInputStream &other);

    int
    peekRaw();

    int
    readRaw();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    readRaw(unsigned char *bufferRef, int offset, int length);

    int
    availableRaw();

    int
    readBlockHeader(bool canBlock);

    void
    refill();

  public:
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit _BlockDataInputStream(InputStream *inputRef);
    ~_BlockDataInputStream() override;

    /**
    @return the mode before the call
    */
    bool
    setBlockDataMode(bool newMode);

    bool
    getBlockDataMode() const;

    /**
    @return the bytes of the current block that were not read
    */
    int
    currentBlockRemaining() const;

    /**
    @return the next byte, that stays to be read, or -1
    */
    int
    peek();

    /**
    @return whether the handles were reset since the last call
    */
    bool
    takeReset();

    int
    read() override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length) override;

    int
    available() override;

    void
    close() override;

    void
    dispose() override;
};

}

#endif
