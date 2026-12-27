#ifndef __JAVA_DATA_OUTPUT__
#define __JAVA_DATA_OUTPUT__

#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.io.DataOutput`: what writes the primitive values of Java, big
endian. Each method throws `IOException` when it fails.

C++ port note: a `String` has UTF-8 bytes, that are converted from and to the
UTF-16 units of Java. An array of bytes has no length, so there is no `write(byte[])`.
*/
class DataOutput {
  public:
    virtual ~DataOutput() {}

    virtual void
    write(int value) = 0;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual void
    write(const unsigned char *bufferRef, int offset, int length) = 0;

    virtual void
    writeBoolean(bool value) = 0;

    /**
    Writes the 8 lowest bits of the value.
    */
    virtual void
    writeByte(int value) = 0;

    /**
    Writes the 16 lowest bits of the value.
    */
    virtual void
    writeShort(int value) = 0;

    /**
    Writes a UTF-16 unit, the 16 lowest bits of the value.
    */
    virtual void
    writeChar(int value) = 0;

    virtual void
    writeInt(int value) = 0;

    virtual void
    writeLong(long long value) = 0;

    virtual void
    writeFloat(float value) = 0;

    virtual void
    writeDouble(double value) = 0;

    /**
    Writes the 8 lowest bits of each UTF-16 unit of the text.
    */
    virtual void
    writeBytes(const String &text) = 0;

    /**
    Writes the UTF-16 units of the text.
    */
    virtual void
    writeChars(const String &text) = 0;

    /**
    Writes the length in bytes, in two, and the text in modified UTF-8.
    @throws UTFDataFormatException when it needs more than 65535 bytes
    */
    virtual void
    writeUTF(const String &text) = 0;
};

}

#endif
