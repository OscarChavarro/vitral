#include <string.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"

const char *const WadArchivePersistence::DIRECTORY_TYPE = "vsdk.toolkit.common.archive.WadDirectory";
const char *const WadArchivePersistence::LUMP_TYPE = "vsdk.toolkit.common.archive.WadLump";

// C++ port note: the most bytes of one call to PersistenceElement::readBytes
static const int READ_PIECE = 0x4000;

BOOLEAN WadArchivePersistence::check(int status, const char *whatRef, String *outProblemRef)
{
    if (status != PERSISTENCE_OK)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "WadArchivePersistence: can not ";
        *outProblemRef += whatRef;
        *outProblemRef += " (status ";
        *outProblemRef += String::valueOf((long)status);
        *outProblemRef += ")";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN WadArchivePersistence::readInt(PersistenceElement &in, long *outValueRef, String *outProblemRef)
{
    long value = 0;

    if (!check(in.readInt32LE(&value), "read the directory", outProblemRef))
    {
        return FALSE;
    }
    *outValueRef = value;
    return TRUE;
}

BOOLEAN WadArchivePersistence::writeText(PersistenceElement &out, const String &text, long size, String *outProblemRef)
{
    unsigned char bytes[WadArchivePersistence::NAME_SIZE];
    const long length = text.length() < size ? text.length() : size;

    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, text.c_str(), (size_t)length);
    return check(out.writeBytes(bytes, 0, (int)size), "write the directory", outProblemRef);
}

BOOLEAN WadArchivePersistence::importDirectory(PersistenceElement &in, WadDirectory *outDirectoryRef, String *outProblemRef)
{
    WadHeader header;

    return importHeader(in, &header, outProblemRef) &&
           check(in.seek(header.getDirectoryPosition()), "seek the directory", outProblemRef) &&
           importEntries(in, header, outDirectoryRef, outProblemRef);
}

BOOLEAN WadArchivePersistence::importHeader(PersistenceElement &in, WadHeader *outHeaderRef, String *outProblemRef)
{
    String identification;
    long count;
    long directoryPosition;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *directoryLabelRef;

    if (!check(in.seek(0), "seek the header", outProblemRef))
    {
        return FALSE;
    }

    directoryLabelRef = in.startLabel(DIRECTORY_TYPE, "header");
    if (!check(in.readFixedSizeAsciiString(IDENTIFICATION_SIZE, &identification), "read the header", outProblemRef) ||
        !readInt(in, &count, outProblemRef) || !readInt(in, &directoryPosition, outProblemRef))
    {
        return FALSE;
    }
    in.endLabel(directoryLabelRef);

    if (count < 0 || directoryPosition < 0)
    {
        *outProblemRef = "WadArchivePersistence: not a WAD file";
        return FALSE;
    }
    *outHeaderRef = WadHeader(identification, count, directoryPosition);
    return TRUE;
}

BOOLEAN WadArchivePersistence::importEntries(PersistenceElement &in, const WadHeader &header,
                                             WadDirectory *outDirectoryRef, String *outProblemRef)
{
    const long count = header.getLumpCount();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpsLabelRef;
    long i;

    ArrayList<WadLump> lumps(count);
    lumpsLabelRef = in.startLabel(DIRECTORY_TYPE, "lumps");
    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(LUMP_TYPE, "lump");
        long position;
        long size;
        String name;

        if (!readInt(in, &position, outProblemRef) || !readInt(in, &size, outProblemRef) ||
            !check(in.readFixedSizeAsciiString(NAME_SIZE, &name), "read the directory", outProblemRef))
        {
            return FALSE;
        }
        lumps.add(WadLump(name, position, size));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpsLabelRef);

    *outDirectoryRef = WadDirectory(header.getIdentification(), lumps);
    return TRUE;
}

BOOLEAN WadArchivePersistence::importLump(PersistenceElement &in, const WadLump &lump,
                                          ArrayList<unsigned char> *outBytesRef, String *outProblemRef)
{
    ArrayList<unsigned char> bytes(lump.getSize() > 0 ? lump.getSize() : 0);
    /// OWN: deleted in this function.
    unsigned char *data;
    int read;
    long done;
    long i;

    if (lump.getSize() <= 0)
    {
        *outBytesRef = bytes;
        return TRUE;
    }
    data = new unsigned char[READ_PIECE];
    if (data == NULL)
    {
        return check(PERSISTENCE_IO_ERROR, "read a lump", outProblemRef);
    }
    read = in.seek(lump.getPosition());
    for (done = 0; read == PERSISTENCE_OK && done < lump.getSize(); done += READ_PIECE)
    {
        const long piece = lump.getSize() - done < READ_PIECE ? lump.getSize() - done : READ_PIECE;

        read = in.readBytes(data, 0, (int)piece);
        if (read == PERSISTENCE_OK)
        {
            for (i = 0; i < piece; i++)
            {
                bytes.add(data[i]);
            }
        }
    }
    delete[] data;
    if (!check(read, "read a lump", outProblemRef))
    {
        return FALSE;
    }
    *outBytesRef = bytes;
    return TRUE;
}

BOOLEAN WadArchivePersistence::exportHeader(PersistenceElement &out, const WadDirectory &directory,
                                            long directoryPosition, String *outProblemRef)
{
    return writeText(out, directory.getIdentification(), IDENTIFICATION_SIZE, outProblemRef) &&
           check(out.writeInt32LE(directory.getLumpCount()), "write the header", outProblemRef) &&
           check(out.writeInt32LE(directoryPosition), "write the header", outProblemRef);
}

BOOLEAN WadArchivePersistence::exportDirectory(PersistenceElement &out, const WadDirectory &directory,
                                               String *outProblemRef)
{
    long i;

    for (i = 0; i < directory.getLumpCount(); i++)
    {
        const WadLump &lump = directory.getLump(i);

        if (!check(out.writeInt32LE(lump.getPosition()), "write the directory", outProblemRef) ||
            !check(out.writeInt32LE(lump.getSize()), "write the directory", outProblemRef) ||
            !writeText(out, lump.getName(), NAME_SIZE, outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}
