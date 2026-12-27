#ifndef __JAVA_OBJECT_INPUT_STREAM__
#define __JAVA_OBJECT_INPUT_STREAM__

#include "java/io/DataInputStream.h"
#include "java/io/InputStream.h"
#include "java/io/ObjectInput.h"
#include "java/io/ObjectStreamConstants.h"
#include "java/io/_BlockDataInputStream.h"
#include "java/util/ArrayList.h"

namespace java {

/**
Emulation of `java.io.ObjectInputStream`: reads the primitive values and objects
written by `ObjectOutputStream`, of this port or of Java.

C++ port note: C++ can not list the fields of a class, so the objects are texts and
nulls. Another object is a value that the caller converts to a text or writes with
the methods of `DataInput`. There are neither `defaultReadObject` nor the
methods that follow the fields and classes of an object.
*/
class ObjectInputStream : public InputStream, public ObjectInput, public ObjectStreamConstants {
  private:
    _BlockDataInputStream blockInput;
    DataInputStream dataInput; // From blockInput
    java::ArrayList<String> handles; // The texts read, in order

    ObjectInputStream(const ObjectInputStream &other);
    ObjectInputStream &operator=(const ObjectInputStream &other);

    int
    peekByte();

    void
    forgetOnReset();

    /// OWN (return): new object, or null; the caller deletes it.
    String *
    readContent(bool oldMode);

    /// OWN (return): new object; the caller deletes it.
    String *
    readText(long long length);

    void
    failWithClass();

  public:
    /**
    Reads the header of the stream, waiting for it.
    @throws StreamCorruptedException when it is not the one of an object stream
    */
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit ObjectInputStream(InputStream *inputRef);
    ~ObjectInputStream() override;

    /**
    @return the text, or null when a null was written
    @throws EOFException when there are no more objects
    @throws OptionalDataException when there is a primitive value
    @throws ClassNotFoundException when it is another object; the stream can
    not be read after it
    */
    /// OWN (return): new object, or null; the caller deletes it.
    String *
    readObject() override;

    /**
    @return the byte, or -1 at the end of the primitive values
    */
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
