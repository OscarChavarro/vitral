#ifndef __VSDK_DOOM_VIEWER_INSTR_SEL__
#define __VSDK_DOOM_VIEWER_INSTR_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"

/**
What an element path names of the instruments of the FM synthesis of a WAD (the GENMIDI lump)

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerInstrumentSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerInstrumentSelection
{
  private:
    String lump;
    int instrument;
    FmInstrumentPart part;

  public:
    /**
    @param inInstrument the index of the instrument, the programs first and then the percussion, or -1 for the lump
    */
    DoomViewerInstrumentSelection(const String &inLump, int inInstrument, const FmInstrumentPart &inPart);

    const String &getLump() const;

    int getInstrument() const;

    const FmInstrumentPart &getPart() const;
};

inline DoomViewerInstrumentSelection::DoomViewerInstrumentSelection(const String &inLump, int inInstrument,
                                                                    const FmInstrumentPart &inPart)
    : lump(inLump), instrument(inInstrument), part(inPart)
{
}

inline const String &DoomViewerInstrumentSelection::getLump() const
{
    return lump;
}

inline int DoomViewerInstrumentSelection::getInstrument() const
{
    return instrument;
}

inline const FmInstrumentPart &DoomViewerInstrumentSelection::getPart() const
{
    return part;
}

#endif
