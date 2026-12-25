#ifndef __VSDK_DOOM_LUMP_BYTES__
#define __VSDK_DOOM_LUMP_BYTES__

#include "java/util/ArrayList.txx"

class PersistenceElement;

/**
The bytes of a lump of the Doom engine, read at once, with the little
endian numbers of its records. A read past the end throws
java::IOException, with the name of the reader.
*/
class DoomLumpBytes
{
  private:
    /// BORROW: string constant; never deleted.
    const char *readerRef;
    java::ArrayList<unsigned char> bytes;

  public:
    /**
    Reads length bytes of the element, inside a label of the type
    */
    /// BORROW: `inReaderRef`: string constant with the name of the reader; never deleted here.
    /// BORROW: `typeRef`, `nameRef`: valid during the call; never deleted here.
    DoomLumpBytes(PersistenceElement &in, int length, const char *inReaderRef, const char *typeRef, const char *nameRef);

    int size() const;
    int readUnsignedByte(int position) const;
    int readShort(int position) const;
    int readInt(int position) const;
    /**
    A name of 8 characters at most, up to its first null character
    */
    java::String readName(int position) const;
    /**
    A text of length characters at most, up to its first null character
    */
    java::String readText(int position, int length) const;
    /**
    Throws java::IOException with the message
    */
    /// BORROW: `messageRef`: valid during the call; never deleted here.
    void fail(const char *messageRef) const;
};

inline int DoomLumpBytes::size() const
{
    return static_cast<int>(bytes.size());
}

#endif
