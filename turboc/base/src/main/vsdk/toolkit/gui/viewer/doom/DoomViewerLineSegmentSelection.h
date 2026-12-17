#ifndef __DOOM_VIEWER_SEG_SEL__
#define __DOOM_VIEWER_SEG_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Line segments of the BSP of a map (its segs) selected in a viewer of the WAD files of the Doom engine: the name of the
lump of the map and the line segment the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSegmentSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerLineSegmentSelection {
private:
    String lump;
    long lineSegment;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSegment the index of the selected line segment among the line segments of the BSP of the map
    (DoomMap::getLineSegments), or -1 when all of them are selected
    */
    DoomViewerLineSegmentSelection(const String& inLump, long inLineSegment);

    const String& getLump() const;
    long getLineSegment() const;
};

inline DoomViewerLineSegmentSelection::DoomViewerLineSegmentSelection(
    const String& inLump, long inLineSegment)
    : lump(inLump), lineSegment(inLineSegment)
{
}

inline const String& DoomViewerLineSegmentSelection::getLump() const
{
    return lump;
}

inline long DoomViewerLineSegmentSelection::getLineSegment() const
{
    return lineSegment;
}

#endif
