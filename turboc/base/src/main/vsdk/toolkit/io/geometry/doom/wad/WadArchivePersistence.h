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
    /// BORROW: string constant; never deleted.
    static const char *const DIRECTORY_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const LUMP_TYPE;

    /// BORROW: `whatRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN check(int status, const char *whatRef, String *outProblemRef);
    /// BORROW: `outValueRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN readInt(PersistenceElement &in, long *outValueRef, String *outProblemRef);

    /**
    The text and null characters up to its size
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN writeText(PersistenceElement &out, const String &text, long size, String *outProblemRef);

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
    /// BORROW: `outDirectoryRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importDirectory(PersistenceElement &in, WadDirectory *outDirectoryRef, String *outProblemRef);
    /**
    The header, at the start of the file
    */
    /// BORROW: `outHeaderRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importHeader(PersistenceElement &in, WadHeader *outHeaderRef, String *outProblemRef);
    /**
    The entries of the directory of the header, at the position of the element
    */
    /// BORROW: `outDirectoryRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importEntries(PersistenceElement &in, const WadHeader &header, WadDirectory *outDirectoryRef,
                                 String *outProblemRef);

    /**
    C++ port note: the bytes are read in pieces, as the count of
    PersistenceElement::readBytes is an int (of 16 bits on Turbo C++ 3.0)
    */
    /// BORROW: `outBytesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importLump(PersistenceElement &in, const WadLump &lump, ArrayList<unsigned char> *outBytesRef,
                              String *outProblemRef);

    /**
    The header, at the position of the element, with the position of the
    directory in the file
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN exportHeader(PersistenceElement &out, const WadDirectory &directory, long directoryPosition,
                                String *outProblemRef);

    /**
    The entries of the directory, at the position of the element
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN exportDirectory(PersistenceElement &out, const WadDirectory &directory, String *outProblemRef);
};

#endif
