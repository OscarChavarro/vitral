#ifndef __VSDK_DMX_GUS_PATCH_MAP_PERS__
#define __VSDK_DMX_GUS_PATCH_MAP_PERS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class PersistenceElement;
class SampledInstrumentMap;

/**
Reads which patch of the Gravis UltraSound plays each instrument in the Doom engine (the DMXGUS lump, DMXGUSC in some
IWADs) as a `SampledInstrumentMap`. The lump is a text with a line for each instrument and its fields separated by
commas (the instrument, its patch with 256, 512, 768 and 1024 KB in the card, and the name of the patch), up to the end
of the lump or its first null character. A # starts a comment that goes to the end of the line; the lines with fewer
fields, as the empty ones and the comments, are not patches.

What is of DMX stays here: its instruments are the programs of General MIDI and then 128 plus each key of the
percussion, the patch depends on the memory of the card, and its file is the one named in the first line that has that
patch, which is not always the line of the patch itself.

C++ port of Java's `vsdk.toolkit.io.music.doom.DmxGusPatchMapPersistence`.
C++ port note: without exceptions (Turbo C++ 3.0), NULL with the message of the IOException of the cpp port in
`outProblem`.
*/
class DmxGusPatchMapPersistence
{
  public:
    /// The fields of a line of a patch
    enum { FIELDS = 6 };
    /// The memory of the cards with all the patches, in kilobytes
    enum { WHOLE_MEMORY = 1024 };
    /// The memory of a synthesizer that is not a card: each instrument has its own patch
    enum { UNLIMITED_MEMORY = 0 };

  private:
    enum { MEMORY_STEP = 256 };
    enum { MEMORY_SIZES = 4 };
    enum { FIRST_PERCUSSION = 128 };
    /// The percussion of the driver of the card, which has more keys than the one of General MIDI
    enum { FIRST_PATCHED_KEY = 27 };
    enum { LAST_PATCHED_KEY = 87 };
    enum { INSTRUMENTS = FIRST_PERCUSSION + GeneralMidi::KEYS };

    DmxGusPatchMapPersistence();

    /**
    The fields of a line without its comment, separated by commas and without the spaces at their ends
    */
    static ArrayList<String> splitLine(const String &line);

    /**
    @param fileOfPatch the name of each patch of INSTRUMENTS
    @return FALSE when a number is not a number
    */
    static BOOLEAN addPatch(SampledInstrumentMap &map, ArrayList<String> &fileOfPatch, const ArrayList<String> &fields,
                            int memory);

    static BOOLEAN isInstrument(int instrument);

  public:
    /**
    The map of the lump, owned by the caller. Throws java::IOException when the lump can not be read or a number of a
    patch is not a number.
    @param memory the memory of the card, in kilobytes, or UNLIMITED_MEMORY
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static SampledInstrumentMap *importPatchMap(PersistenceElement &in, long length, int memory, String *outProblemRef);
};

#endif
