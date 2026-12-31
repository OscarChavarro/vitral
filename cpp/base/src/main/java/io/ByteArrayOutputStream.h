#ifndef __BYTE_ARRAY_OUTPUT_STREAM__
#define __BYTE_ARRAY_OUTPUT_STREAM__

#include "java/io/OutputStream.h"

namespace java {

/**
C++ port of `java.io.ByteArrayOutputStream`: the written bytes are kept in a
buffer that grows as needed.

Deviations from Java: `toByteArray` gives the internal buffer instead of a
copy; it is valid until the next write, `reset` or the destruction of the
stream. When the buffer can not grow, a write throws `RuntimeException`
(Java throws `OutOfMemoryError`).
*/
class ByteArrayOutputStream : public OutputStream {
  protected:
    // The protected fields of Java's class: the buffer and the number of
    // bytes written in it.
    /// OWN: memory from `realloc`; released with `free` in the destructor.
    unsigned char *buf;
    int count;

  private:
    int capacity;

    void
    ensureCapacity(int minimumCapacity);

  public:
    ByteArrayOutputStream();

    /**
    @throws IllegalArgumentException when `initialSize` is negative
    */
    explicit ByteArrayOutputStream(int initialSize);
    ByteArrayOutputStream(const ByteArrayOutputStream &) = delete;
    ByteArrayOutputStream &operator=(const ByteArrayOutputStream &) = delete;
    ~ByteArrayOutputStream() override;

    void
    write(int value) override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length) override;

    void
    flush() override;

    /**
    As in Java, closing has no effect: the bytes stay available.
    */
    void
    close() override;

    void
    dispose() override;

    int
    size() const;

    /// BORROW (return): bytes of this stream; valid until the next write or its end; never deleted
    /// by the caller.
    const unsigned char *
    toByteArray() const;

    void
    reset();


};

}

#endif
