#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/nio/BufferUnderflowException.h"
#include "java/nio/ByteBuffer.h"

ByteBuffer
ByteBuffer::wrap(unsigned char *arrayRef, int length)
{
    if ( length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    return ByteBuffer(arrayRef, length);
}

ByteBuffer &
ByteBuffer::get(unsigned char *destinationRef, int offset, int length)
{
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    if ( length > remaining() ) {
        throw BufferUnderflowException();
    }
    if ( length > 0 ) {
        memcpy(destinationRef + offset, bytes + position(), (size_t)length);
        position(position() + length);
    }
    return *this;
}
