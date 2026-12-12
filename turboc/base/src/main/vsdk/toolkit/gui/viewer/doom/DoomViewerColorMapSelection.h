#ifndef __DOOM_VIEWER_COLOR_MAP_SEL__
#define __DOOM_VIEWER_COLOR_MAP_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A light map of a lump of light maps (COLORMAP), as `DoomViewerElementPath`
gives it. It is immutable.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerColorMapSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerColorMapSelection {
private:
    String lump;
    long map;

public:
    /**
    @param lump the name of the lump, such as `"COLORMAP"`
    @param map the index of the map in the lump
    */
    DoomViewerColorMapSelection(const String& lump, long map);

    const String& getLump() const;
    long getMap() const;
    String getMapName() const;
};

inline DoomViewerColorMapSelection::DoomViewerColorMapSelection(
    const String& inLump, long inMap)
    : lump(inLump), map(inMap)
{
}

inline const String& DoomViewerColorMapSelection::getLump() const
{
    return lump;
}

inline long DoomViewerColorMapSelection::getMap() const
{
    return map;
}

/**
@return the name of the map, such as `"colorMap[0]"`
*/
inline String DoomViewerColorMapSelection::getMapName() const
{
    String name("colorMap[");
    name += String::valueOf(map);
    name += "]";
    return name;
}

#endif
