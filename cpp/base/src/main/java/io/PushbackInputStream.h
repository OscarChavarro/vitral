#ifndef __JAVA_PUSHBACK_INPUT_STREAM__
#define __JAVA_PUSHBACK_INPUT_STREAM__

#include "java/io/InputStream.h"

namespace java {

/**
Emulation of `java.io.PushbackInputStream`: a stream that can take back bytes
that were read, which the next reads give again.
*/
class PushbackInputStream : public InputStream {
  private:
    /// BORROW: stream of the caller, null once closed; must outlive this one; never deleted here.
    InputStream *inputRef;
    /// OWN: deleted in the destructor.
    unsigned char *pushed;
    int size;
    // First of the bytes given back; `size` when there is none
    int position;

    PushbackInputStream(const PushbackInputStream &other);
    PushbackInputStream &operator=(const PushbackInputStream &other);

    void
    requireOpen() const;

  public:
    /**
    @param size bytes that can be given back
    @throws IllegalArgumentException when `size` is not positive
    */
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit PushbackInputStream(InputStream *inputRef, int size = 1);
    ~PushbackInputStream() override;

    /**
    @throws IOException when this stream is closed, as all its methods but
    `close`
    */
    int
    read() override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length) override;

    /**
    Gives back a byte: the next read returns it.
    @throws IOException when there is no room for it
    */
    void
    unread(int value);

    /**
    Gives back some bytes: the next read returns the one at `offset`.
    @throws IOException when there is no room for them
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    unread(const unsigned char *bufferRef, int offset, int length);

    long
    skip(long count) override;

    int
    available() override;

    /**
    Closes also the other stream.
    */
    void
    close() override;

    void
    dispose() override;
};

}

#endif
