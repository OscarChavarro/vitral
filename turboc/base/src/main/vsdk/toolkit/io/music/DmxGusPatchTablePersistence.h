#ifndef __VSDK_DMX_GUS_TABLE_PERSIST__
#define __VSDK_DMX_GUS_TABLE_PERSIST__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class DmxGusPatchTable;
class PersistenceElement;

/**
Reads the table of patches of the Gravis UltraSound of DMX (the DMXGUS lump, DMXGUSC in some IWADs): a text with a
line for each instrument and its fields separated by commas (the instrument, its patch with 256, 512, 768 and 1024
KB, and the name of the patch), up to the end of the lump or its first null character. A # starts a comment that goes to the end of the line; the lines with fewer fields,
as the empty ones and the comments, are not patches.
*/
class DmxGusPatchTablePersistence
{
  public:
    /// The fields of a line of a patch
    enum { FIELDS = 6 };

  private:
    static ArrayList<String> splitLine(const String &line);

  public:
    /**
    The table of the lump, owned by the caller. Throws java::IOException when the lump can not be read or a number
    of a patch is not a number.

    C++ port note: without exceptions (Turbo C++ 3.0), NULL with the
    message of the IOException of the cpp port in `outProblem`
    */
    static DmxGusPatchTable *importPatchTable(PersistenceElement &in, long length, String *outProblem);
};

#endif
