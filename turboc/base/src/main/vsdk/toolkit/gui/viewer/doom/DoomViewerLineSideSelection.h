#ifndef __DOOM_VIEWER_LINE_SIDE_SEL__
#define __DOOM_VIEWER_LINE_SIDE_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Sides of the lines of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the side the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSideSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerLineSideSelection {
private:
    String lump;
    long lineSide;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSide the index of the selected side among the sides of the map, or -1 when all of them are selected
    */
    DoomViewerLineSideSelection(const String& inLump, long inLineSide);

    const String& getLump() const;
    long getLineSide() const;
};

inline DoomViewerLineSideSelection::DoomViewerLineSideSelection(
    const String& inLump, long inLineSide)
    : lump(inLump), lineSide(inLineSide)
{
}

inline const String& DoomViewerLineSideSelection::getLump() const
{
    return lump;
}

inline long DoomViewerLineSideSelection::getLineSide() const
{
    return lineSide;
}

#endif
