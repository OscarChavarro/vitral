#ifndef __JAVA_DATA_INPUT_STREAM__
#define __JAVA_DATA_INPUT_STREAM__

#include "java/io/DataInput.h"
#include "java/io/InputStream.h"

namespace java {

/**
Emulation of `java.io.DataInputStream`: reads the primitive values of Java,
big endian, from another stream.
*/
class DataInputStream : public InputStream, public DataInput {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    InputStream *inputRef;
    int peeked; // Byte read after a carriage return that was not a line feed, or -1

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
    Reads all the bytes, waiting for them.
    @throws EOFException when the stream ends before
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    readFully(unsigned char *bufferRef, int offset, int length) override;

    /**
    @return the bytes skipped, fewer than `count` at the end of the stream
    */
    int
    skipBytes(int count) override;

    bool
    readBoolean() override;

    signed char
    readByte() override;

    /**
    @return the byte without sign, from 0 to 255
    */
    int
    readUnsignedByte() override;

    short
    readShort() override;

    int
    readUnsignedShort() override;

    /**
    @return a UTF-16 unit
    */
    unsigned short
    readChar() override;

    int
    readInt() override;

    long long
    readLong() override;

    float
    readFloat() override;

    double
    readDouble() override;

    /**
    Reads the bytes up to a line end, each one as a character (ISO 8859-1).
    C++ port note: at the end of the stream the text is empty, where Java
    gives null.
    */
    String
    readLine() override;

    /**
    Reads what `writeUTF` writes.
    @throws UTFDataFormatException when it is not modified UTF-8
    */
    String
    readUTF() override;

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
