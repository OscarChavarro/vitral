#ifndef __JAVA_DATA_INPUT_STREAM__
#define __JAVA_DATA_INPUT_STREAM__

#include "java/io/InputStream.h"

namespace java {

/**
Emulation of `java.io.DataInputStream`: reads the primitive values of Java,
big endian, from another stream.

As in Java, the methods that read a value throw `EOFException` when the stream
ends before it.
*/
class DataInputStream : public InputStream {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    InputStream *inputRef;

    DataInputStream(const DataInputStream &other);
    DataInputStream &operator=(const DataInputStream &other);

  public:
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit DataInputStream(InputStream *inputRef);
    ~DataInputStream() override;

    int
    read() override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length) override;

    /**
    @return the byte without sign, from 0 to 255
    */
    int
    readUnsignedByte();

    signed char
    readByte();

    bool
    readBoolean();

    short
    readShort();

    int
    readInt();

    long long
    readLong();

    float
    readFloat();

    /**
    Reads all the bytes, waiting for them.
    @throws EOFException when the stream ends before
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    readFully(unsigned char *bufferRef, int offset, int length);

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
