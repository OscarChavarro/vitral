#ifndef __DATA_OUTPUT_STREAM__
#define __DATA_OUTPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"

/**
Emulation of `java.io.DataOutputStream`: writes the primitive values of Java,
big endian, to another stream.
*/
class DataOutputStream : public OutputStream {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    OutputStream *outputRef;
    long written;
    BOOLEAN closed;

    DataOutputStream(const DataOutputStream &other);
    DataOutputStream &operator=(const DataOutputStream &other);

    void
    count(int bytes);

    /** Writes the lowest bytes of the value, the highest of them first */
    void
    writeBytesOf(unsigned long bits, int size);

    /** Writes the bytes of a number of the machine, that is little endian */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void
    writeReversed(const unsigned char *bytesRef, int size);

  public:
    /// BORROW: `outputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit DataOutputStream(OutputStream *outputRef);
    ~DataOutputStream();

    void
    write(int value);

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length);

    /**
    Writes the 8 lowest bits of the value.
    */
    void
    writeByte(int value);

    void
    writeBoolean(BOOLEAN value);

    /**
    Writes the 16 lowest bits of the value.
    */
    void
    writeShort(int value);

    /**
    Writes a UTF-16 unit, the 16 lowest bits of the value.
    */
    void
    writeChar(int value);

    void
    writeInt(long value);

    void
    writeLong(long long value);

    void
    writeFloat(float value);

    void
    writeDouble(double value);

    /**
    Writes the 8 lowest bits of each UTF-16 unit of the text.
    */
    void
    writeBytes(const String &text);

    /**
    Writes the UTF-16 units of the text.
    */
    void
    writeChars(const String &text);

    /**
    Writes the length in bytes, in two, and the text in modified UTF-8.
    @throws UTFDataFormatException when it needs more than 65535 bytes
    */
    void
    writeUTF(const String &text);

    void
    flush();

    /**
    Closes also the other stream, even when it can not be flushed.
    */
    void
    close();

    /**
    @return the bytes written, at most 2147483647 (the `int` of Java, of 32
    bits)
    */
    long
    size() const;
};

#endif
