#ifndef __DOOM_VIEWER_THING_SEL__
#define __DOOM_VIEWER_THING_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Things of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
thing the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerThingSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerThingSelection {
private:
    String lump;
    long thing;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inThing the index of the selected thing among the things of the map, or -1 when all of them are selected
    */
    DoomViewerThingSelection(const String& inLump, long inThing);

    const String& getLump() const;
    long getThing() const;
};

inline DoomViewerThingSelection::DoomViewerThingSelection(
    const String& inLump, long inThing)
    : lump(inLump), thing(inThing)
{
}

inline const String& DoomViewerThingSelection::getLump() const
{
    return lump;
}

inline long DoomViewerThingSelection::getThing() const
{
    return thing;
}

#endif
