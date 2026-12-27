#ifndef __JAVA_DATA_INPUT__
#define __JAVA_DATA_INPUT__

#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.io.DataInput`: what reads the primitive values of Java, big
endian. The methods that read a value throw `EOFException` when the stream ends
before it.

C++ port note: a `String` has UTF-8 bytes, that are converted from and to the
UTF-16 units of Java. An array of bytes has no length, so there is no `readFully(byte[])`.
*/
class DataInput {
  public:
    virtual ~DataInput() {}

    /**
    Reads all the bytes, waiting for them.
    @throws EOFException when the stream ends before
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual void
    readFully(unsigned char *bufferRef, int offset, int length) = 0;

    /**
    @return the bytes skipped, fewer than `count` at the end of the stream
    */
    virtual int
    skipBytes(int count) = 0;

    virtual bool
    readBoolean() = 0;

    virtual signed char
    readByte() = 0;

    /**
    @return the byte without sign, from 0 to 255
    */
    virtual int
    readUnsignedByte() = 0;

    virtual short
    readShort() = 0;

    virtual int
    readUnsignedShort() = 0;

    /**
    @return a UTF-16 unit
    */
    virtual unsigned short
    readChar() = 0;

    virtual int
    readInt() = 0;

    virtual long long
    readLong() = 0;

    virtual float
    readFloat() = 0;

    virtual double
    readDouble() = 0;

    /**
    Reads the bytes up to a line end, each one as a character (ISO 8859-1).
    C++ port note: at the end of the stream the text is empty, where Java
    gives null.
    */
    virtual String
    readLine() = 0;

    /**
    Reads what `writeUTF` writes.
    @throws UTFDataFormatException when it is not modified UTF-8
    */
    virtual String
    readUTF() = 0;
};

}

#endif
