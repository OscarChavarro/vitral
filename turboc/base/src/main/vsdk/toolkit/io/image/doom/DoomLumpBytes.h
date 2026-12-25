#ifndef __VSDK_DOOM_LUMP_BYTES__
#define __VSDK_DOOM_LUMP_BYTES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class PersistenceElement;

/**
The bytes of a lump of the Doom engine, read at once, with the little
endian numbers of its records. A read past the end throws
java::IOException, with the name of the reader.

C++ port note: without exceptions (Turbo C++ 3.0), the lump keeps the first
failure, as the message of the IOException of the cpp port, in the text
that `outProblem` points to (empty at the construction): a read past the
end gives 0, and the readers check hasFailed() before they use what they
read, and give the message to their caller.
*/
class DoomLumpBytes
{
  private:
    /// BORROW: string constant; never deleted.
    const char *readerRef;
    ArrayList<unsigned char> bytes;
    /// BORROW: text of the caller; must outlive this object; never deleted here.
    String *problemRef;

  public:
    /**
    Reads length bytes of the element, inside a label of the type
    */
    /// BORROW: `inReaderRef`: string constant with the name of the reader; never deleted here.
    /// BORROW: `typeRef`, `nameRef`: valid during the call; never deleted here.
    /// BORROW: `outProblemRef`: kept in attribute `problemRef` (see its owner); never deleted here.
    DoomLumpBytes(PersistenceElement &in, long length, const char *inReaderRef, const char *typeRef, const char *nameRef,
                  String *outProblemRef);

    long size() const;
    long readUnsignedByte(long position) const;
    long readShort(long position) const;
    long readInt(long position) const;

    /**
    A name of 8 characters at most, up to its first null character
    */
    String readName(long position) const;

    /**
    A text of length characters at most, up to its first null character
    */
    String readText(long position, long length) const;

    /**
    Throws java::IOException with the message

    C++ port note: keeps the message, when it is the first failure
    */
    /// BORROW: `messageRef`: valid during the call; never deleted here.
    void fail(const char *messageRef) const;

    /**
    C++ port note: whether a read or a check has failed (fail)
    */
    BOOLEAN hasFailed() const;
};

inline long DoomLumpBytes::size() const
{
    return ((long)(bytes.size()));
}

inline BOOLEAN DoomLumpBytes::hasFailed() const
{
    return !problemRef->isEmpty();
}

#endif
