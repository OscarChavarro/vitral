#include <string.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"

const char *const WadArchivePersistence::DIRECTORY_TYPE = "vsdk.toolkit.common.archive.WadDirectory";
const char *const WadArchivePersistence::LUMP_TYPE = "vsdk.toolkit.common.archive.WadLump";

// C++ port note: the most bytes of one call to PersistenceElement::readBytes
static const int READ_PIECE = 0x4000;

BOOLEAN WadArchivePersistence::check(int status, const char *what, String *outProblem)
{
    if (status != PERSISTENCE_OK)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "WadArchivePersistence: can not ";
        *outProblem += what;
        *outProblem += " (status ";
        *outProblem += String::valueOf((long)status);
        *outProblem += ")";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN WadArchivePersistence::readInt(PersistenceElement &in, long *outValue, String *outProblem)
{
    long value = 0;

    if (!check(in.readInt32LE(&value), "read the directory", outProblem))
    {
        return FALSE;
    }
    *outValue = value;
    return TRUE;
}

BOOLEAN WadArchivePersistence::writeText(PersistenceElement &out, const String &text, long size, String *outProblem)
{
    unsigned char bytes[WadArchivePersistence::NAME_SIZE];
    const long length = text.length() < size ? text.length() : size;

    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, text.c_str(), (size_t)length);
    return check(out.writeBytes(bytes, 0, (int)size), "write the directory", outProblem);
}

BOOLEAN WadArchivePersistence::importDirectory(PersistenceElement &in, WadDirectory *outDirectory, String *outProblem)
{
    WadHeader header;

    return importHeader(in, &header, outProblem) &&
           check(in.seek(header.getDirectoryPosition()), "seek the directory", outProblem) &&
           importEntries(in, header, outDirectory, outProblem);
}

BOOLEAN WadArchivePersistence::importHeader(PersistenceElement &in, WadHeader *outHeader, String *outProblem)
{
    String identification;
    long count;
    long directoryPosition;
    PersistenceLabel *directoryLabel;

    if (!check(in.seek(0), "seek the header", outProblem))
    {
        return FALSE;
    }

    directoryLabel = in.startLabel(DIRECTORY_TYPE, "header");
    if (!check(in.readFixedSizeAsciiString(IDENTIFICATION_SIZE, &identification), "read the header", outProblem) ||
        !readInt(in, &count, outProblem) || !readInt(in, &directoryPosition, outProblem))
    {
        return FALSE;
    }
    in.endLabel(directoryLabel);

    if (count < 0 || directoryPosition < 0)
    {
        *outProblem = "WadArchivePersistence: not a WAD file";
        return FALSE;
    }
    *outHeader = WadHeader(identification, count, directoryPosition);
    return TRUE;
}

BOOLEAN WadArchivePersistence::importEntries(PersistenceElement &in, const WadHeader &header,
                                             WadDirectory *outDirectory, String *outProblem)
{
    const long count = header.getLumpCount();
    PersistenceLabel *lumpsLabel;
    long i;

    ArrayList<WadLump> lumps(count);
    lumpsLabel = in.startLabel(DIRECTORY_TYPE, "lumps");
    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(LUMP_TYPE, "lump");
        long position;
        long size;
        String name;

        if (!readInt(in, &position, outProblem) || !readInt(in, &size, outProblem) ||
            !check(in.readFixedSizeAsciiString(NAME_SIZE, &name), "read the directory", outProblem))
        {
            return FALSE;
        }
        lumps.add(WadLump(name, position, size));
        in.endLabel(label);
    }
    in.endLabel(lumpsLabel);

    *outDirectory = WadDirectory(header.getIdentification(), lumps);
    return TRUE;
}

BOOLEAN WadArchivePersistence::importLump(PersistenceElement &in, const WadLump &lump,
                                          ArrayList<unsigned char> *outBytes, String *outProblem)
{
    ArrayList<unsigned char> bytes(lump.getSize() > 0 ? lump.getSize() : 0);
    unsigned char *data;
    int read;
    long done;
    long i;

    if (lump.getSize() <= 0)
    {
        *outBytes = bytes;
        return TRUE;
    }
    data = new unsigned char[READ_PIECE];
    if (data == NULL)
    {
        return check(PERSISTENCE_IO_ERROR, "read a lump", outProblem);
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
    if (!check(read, "read a lump", outProblem))
    {
        return FALSE;
    }
    *outBytes = bytes;
    return TRUE;
}

BOOLEAN WadArchivePersistence::exportHeader(PersistenceElement &out, const WadDirectory &directory,
                                            long directoryPosition, String *outProblem)
{
    return writeText(out, directory.getIdentification(), IDENTIFICATION_SIZE, outProblem) &&
           check(out.writeInt32LE(directory.getLumpCount()), "write the header", outProblem) &&
           check(out.writeInt32LE(directoryPosition), "write the header", outProblem);
}

BOOLEAN WadArchivePersistence::exportDirectory(PersistenceElement &out, const WadDirectory &directory,
                                               String *outProblem)
{
    long i;

    for (i = 0; i < directory.getLumpCount(); i++)
    {
        const WadLump &lump = directory.getLump(i);

        if (!check(out.writeInt32LE(lump.getPosition()), "write the directory", outProblem) ||
            !check(out.writeInt32LE(lump.getSize()), "write the directory", outProblem) ||
            !writeText(out, lump.getName(), NAME_SIZE, outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}
