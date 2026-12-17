#ifndef __DOOM_VIEWER_NODE_SEL__
#define __DOOM_VIEWER_NODE_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Nodes of the BSP of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the node the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerNodeSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerNodeSelection {
private:
    String lump;
    long node;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inNode the index of the selected node among the nodes of the BSP of the map, or -1 when all of them are
    selected
    */
    DoomViewerNodeSelection(const String& inLump, long inNode);

    const String& getLump() const;
    long getNode() const;
};

inline DoomViewerNodeSelection::DoomViewerNodeSelection(
    const String& inLump, long inNode)
    : lump(inLump), node(inNode)
{
}

inline const String& DoomViewerNodeSelection::getLump() const
{
    return lump;
}

inline long DoomViewerNodeSelection::getNode() const
{
    return node;
}

#endif
