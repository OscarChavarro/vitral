#ifndef __JAVA_OBJECT_OUTPUT_STREAM__
#define __JAVA_OBJECT_OUTPUT_STREAM__

#include "java/io/DataOutputStream.h"
#include "java/io/ObjectOutput.h"
#include "java/io/ObjectStreamConstants.h"
#include "java/io/OutputStream.h"
#include "java/io/_BlockDataOutputStream.h"

namespace java {

/**
Emulation of `java.io.ObjectOutputStream`: writes primitive values and objects in the
binary protocol of Java, so that a Java program can read them.

C++ port note: C++ can not list the fields of a class, so the objects are texts and
nulls. Another object is a value that the caller converts to a text or writes with
the methods of `DataOutput`. There are neither `defaultWriteObject` nor the
methods that follow the fields and classes of an object.
A `String` is a value, without identity: writing one twice writes its text twice,
as two objects of Java that are equal, and not a reference to the first.
*/
class ObjectOutputStream : public OutputStream, public ObjectOutput, public ObjectStreamConstants {
  private:
    _BlockDataOutputStream blockOutput;
    DataOutputStream dataOutput; // To blockOutput

    ObjectOutputStream(const ObjectOutputStream &other);
    ObjectOutputStream &operator=(const ObjectOutputStream &other);

  protected:
    /**
    Gives the kept bytes to the other stream, without flushing it.
    */
    void
    drain();

  public:
    /**
    Writes the header of the stream, that `flush` gives to the other one.
    */
    /// BORROW: `outputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit ObjectOutputStream(OutputStream *outputRef);
    ~ObjectOutputStream() override;

    void
    writeObject(const String &text) override;

    /**
    @throws NotSerializableException unless the object is null
    */
    /// BORROW: `objectRef`: may be null; valid during the call; never deleted here.
    void
    writeObject(const Object *objectRef) override;

    /**
    Tells the reader to forget the objects read before.
    */
    void
    reset();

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
    Closes also the other stream.
    */
    void
    close() override;
};

}

#endif
