#ifndef __DATA_INPUT_STREAM__
#define __DATA_INPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"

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
    ~DataInputStream();

    int
    read();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length);

    /**
    @return the byte without sign, from 0 to 255
    */
    int
    readUnsignedByte();

    signed char
    readByte();

    BOOLEAN
    readBoolean();

    short
    readShort();

    /**
    @return the `int` of Java, of 32 bits
    */
    long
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
    skip(long count);

    int
    available();

    /**
    Closes also the other stream.
    */
    void
    close();

    void
    dispose();
};

#endif
