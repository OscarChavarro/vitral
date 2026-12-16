#ifndef __DOOM_VIEWER_SECTOR_SEL__
#define __DOOM_VIEWER_SECTOR_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Sectors of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the sector the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerSectorSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerSectorSelection {
private:
    String lump;
    long sector;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inSector the index of the selected sector among the sectors of the map, or -1 when all of them are selected
    */
    DoomViewerSectorSelection(const String& inLump, long inSector);

    const String& getLump() const;
    long getSector() const;
};

inline DoomViewerSectorSelection::DoomViewerSectorSelection(
    const String& inLump, long inSector)
    : lump(inLump), sector(inSector)
{
}

inline const String& DoomViewerSectorSelection::getLump() const
{
    return lump;
}

inline long DoomViewerSectorSelection::getSector() const
{
    return sector;
}

#endif
