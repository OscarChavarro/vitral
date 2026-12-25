#ifndef __BYTE_BUFFER__
#define __BYTE_BUFFER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/nio/Buffer.h"

/**
Emulation of `java.nio.ByteBuffer`, the part that a channel needs: a buffer
over an array of bytes of the caller, which is not copied nor owned.

Deviations from Java: the bytes are `unsigned char`, as in the rest of the
port, and an array has no length of its own, so it is a parameter and only
negative offsets and lengths are rejected.
*/
class ByteBuffer : public Buffer {
  private:
    /// BORROW: array of the caller; must outlive this buffer; never deleted here.
    unsigned char *const bytes;

    /// BORROW: `arrayRef`: array of the caller; must outlive the buffer; never deleted here.
    ByteBuffer(unsigned char *arrayRef, int length) : Buffer(length), bytes(arrayRef) {}

  public:
    /**
    A buffer over the whole array.
    @throws IndexOutOfBoundsException when the length is negative
    */
    /// BORROW: `arrayRef`: array of the caller; must outlive the buffer; never deleted here.
    static ByteBuffer wrap(unsigned char *arrayRef, int length);

    /// @return the array of the buffer
    /// BORROW (return): array of the caller that made the buffer; never deleted here.
    unsigned char *array() const { return bytes; }

    /**
    Copies the next `length` bytes to `destinationRef`, from its index `offset`.
    @throws IndexOutOfBoundsException when the offset or the length are negative
    @throws BufferUnderflowException when fewer bytes remain
    */
    /// BORROW: `destinationRef`: valid during the call; never deleted here.
    ByteBuffer &get(unsigned char *destinationRef, int offset, int length);
};

#endif
