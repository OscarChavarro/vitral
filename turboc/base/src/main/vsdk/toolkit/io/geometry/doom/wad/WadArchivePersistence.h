#ifndef __VSDK_WAD_ARCHIVE_PERSIST__
#define __VSDK_WAD_ARCHIVE_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadHeader.h"

class PersistenceElement;

/**
Reads and writes the header and the directory of a WAD file, and reads the
bytes of its lumps.

The element holds the whole file and is seekable: the positions of the file
count from its first byte. The reader labels the header and every entry, so
that a MonitoredPersistenceElement can describe the bytes. A read or a write
that fails throws java::IOException.

C++ port note: without exceptions (Turbo C++ 3.0), each operation returns
FALSE and writes the message of the IOException of the cpp port in
`outProblem` when it fails, and its result in its `out` parameter.
*/
class WadArchivePersistence
{
  private:
    // Type names of the labels, as the classes are named in VITRAL
    static const char *const DIRECTORY_TYPE;
    static const char *const LUMP_TYPE;

    static BOOLEAN check(int status, const char *what, String *outProblem);
    static BOOLEAN readInt(PersistenceElement &in, long *outValue, String *outProblem);

    /**
    The text and null characters up to its size
    */
    static BOOLEAN writeText(PersistenceElement &out, const String &text, long size, String *outProblem);

  public:
    // Sizes, in bytes: the header (identification, lump count, position of the
    // directory), an entry of the directory (position, size, name) and a name
    enum { HEADER_SIZE = 12 };
    enum { ENTRY_SIZE = 16 };
    enum { NAME_SIZE = 8 };
    enum { IDENTIFICATION_SIZE = 4 };

    /**
    The header and then the directory, wherever the header says it is
    */
    static BOOLEAN importDirectory(PersistenceElement &in, WadDirectory *outDirectory, String *outProblem);
    /**
    The header, at the start of the file
    */
    static BOOLEAN importHeader(PersistenceElement &in, WadHeader *outHeader, String *outProblem);
    /**
    The entries of the directory of the header, at the position of the element
    */
    static BOOLEAN importEntries(PersistenceElement &in, const WadHeader &header, WadDirectory *outDirectory,
                                 String *outProblem);

    /**
    C++ port note: the bytes are read in pieces, as the count of
    PersistenceElement::readBytes is an int (of 16 bits on Turbo C++ 3.0)
    */
    static BOOLEAN importLump(PersistenceElement &in, const WadLump &lump, ArrayList<unsigned char> *outBytes,
                              String *outProblem);

    /**
    The header, at the position of the element, with the position of the
    directory in the file
    */
    static BOOLEAN exportHeader(PersistenceElement &out, const WadDirectory &directory, long directoryPosition,
                                String *outProblem);

    /**
    The entries of the directory, at the position of the element
    */
    static BOOLEAN exportDirectory(PersistenceElement &out, const WadDirectory &directory, String *outProblem);
};

#endif
