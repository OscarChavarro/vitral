#ifndef __JAVA_DATA_OUTPUT_STREAM__
#define __JAVA_DATA_OUTPUT_STREAM__

#include "java/io/DataOutput.h"
#include "java/io/OutputStream.h"

namespace java {

/**
Emulation of `java.io.DataOutputStream`: writes the primitive values of Java,
big endian, to another stream.
*/
class DataOutputStream : public OutputStream, public DataOutput {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    OutputStream *outputRef;
    int written;
    bool closed;

    DataOutputStream(const DataOutputStream &other);
    DataOutputStream &operator=(const DataOutputStream &other);

    void
    count(int bytes);

    /** Writes the lowest bytes of the value, the highest of them first */
    void
    writeBytesOf(unsigned long long bits, int size);

  public:
    /// BORROW: `outputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit DataOutputStream(OutputStream *outputRef);
    ~DataOutputStream() override;

    void
    write(int value) override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length) override;

    void
    writeBoolean(bool value) override;

    /**
    Writes the 8 lowest bits of the value.
    */
    void
    writeByte(int value) override;

    /**
    Writes the 16 lowest bits of the value.
    */
    void
    writeShort(int value) override;

    /**
    Writes a UTF-16 unit, the 16 lowest bits of the value.
    */
    void
    writeChar(int value) override;

    void
    writeInt(int value) override;

    void
    writeLong(long long value) override;

    void
    writeFloat(float value) override;

    void
    writeDouble(double value) override;

    /**
    Writes the 8 lowest bits of each UTF-16 unit of the text.
    */
    void
    writeBytes(const String &text) override;

    /**
    Writes the UTF-16 units of the text.
    */
    void
    writeChars(const String &text) override;

    /**
    Writes the length in bytes, in two, and the text in modified UTF-8.
    @throws UTFDataFormatException when it needs more than 65535 bytes
    */
    void
    writeUTF(const String &text) override;

    void
    flush() override;

    /**
    Closes also the other stream, even when it can not be flushed.
    */
    void
    close() override;

    /**
    @return the bytes written, at most `Integer.MAX_VALUE`
    */
    int
    size() const;
};

}

#endif
