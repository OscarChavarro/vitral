#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"

// C++ port note: the most bytes of one call to PersistenceElement::readBytes,
// whose count is an int (of 16 bits on Turbo C++ 3.0)
static const int READ_PIECE = 0x4000;

DoomLumpBytes::DoomLumpBytes(PersistenceElement &in, long length, const char *inReaderRef, const char *typeRef,
                             const char *nameRef, String *outProblemRef)
    : readerRef(inReaderRef), bytes(), problemRef(outProblemRef)
{
    long i;
    long done;
    int status;

    if (length < 0)
    {
        fail("negative length");
        return;
    }
    for (i = 0; i < length; i++)
    {
        bytes.add(0);
    }
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(typeRef, nameRef);
    status = PERSISTENCE_OK;
    for (done = 0; status == PERSISTENCE_OK && done < length; done += READ_PIECE)
    {
        const long piece = length - done < READ_PIECE ? length - done : READ_PIECE;

        status = in.readBytes(&bytes.get(done), 0, (int)piece);
    }
    in.endLabel(labelRef);
    if (status != PERSISTENCE_OK)
    {
        fail("can not read the lump");
    }
}

long DoomLumpBytes::readUnsignedByte(long position) const
{
    if (position < 0 || position >= size())
    {
        fail("read past the end of the lump");
        return 0;
    }
    return bytes.get(position);
}

long DoomLumpBytes::readShort(long position) const
{
    const long value = readUnsignedByte(position) | (readUnsignedByte(position + 1) << 8);

    return value >= 0x8000L ? value - 0x10000L : value;
}

/**
C++ port note: the bits of the int of 32 bits of the cpp port, as a long
*/
long DoomLumpBytes::readInt(long position) const
{
    const unsigned long value = ((unsigned long)(readUnsignedByte(position))) |
                                (((unsigned long)(readUnsignedByte(position + 1))) << 8) |
                                (((unsigned long)(readUnsignedByte(position + 2))) << 16) |
                                (((unsigned long)(readUnsignedByte(position + 3))) << 24);

    if (value >= 0x80000000UL)
    {
        return -((long)(0xFFFFFFFFUL - value)) - 1L;
    }
    return (long)value;
}

String DoomLumpBytes::readName(long position) const
{
    return readText(position, 8);
}

String DoomLumpBytes::readText(long position, long length) const
{
    String text;
    long i;

    for (i = 0; i < length; i++)
    {
        const char c = ((char)(readUnsignedByte(position + i)));

        if (c == 0)
        {
            break;
        }
        char characters[2];

        characters[0] = c;
        characters[1] = 0;
        text += characters;
    }
    return text;
}

void DoomLumpBytes::fail(const char *messageRef) const
{
    if (problemRef->isEmpty())
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *problemRef = readerRef;
        *problemRef += ": ";
        *problemRef += messageRef;
    }
}
