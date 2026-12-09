#ifndef __VSDK_DMX_GUS_PATCH_TABLE_PERSISTENCE__
#define __VSDK_DMX_GUS_PATCH_TABLE_PERSISTENCE__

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
    static constexpr int FIELDS = 6;

  private:
    static java::ArrayList<java::String> splitLine(const java::String &line);

  public:
    /**
    The table of the lump, owned by the caller. Throws java::IOException when the lump can not be read or a number
    of a patch is not a number.
    */
    static DmxGusPatchTable *importPatchTable(PersistenceElement &in, int length);
};

#endif
