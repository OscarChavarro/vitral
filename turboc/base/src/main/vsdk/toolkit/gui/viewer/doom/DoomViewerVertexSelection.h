#ifndef __DOOM_VIEWER_VERTEX_SEL__
#define __DOOM_VIEWER_VERTEX_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Vertices of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
vertex the user selected in it, or all of them (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerVertexSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerVertexSelection {
private:
    String lump;
    long vertex;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inVertex the index of the selected vertex among the vertices of the map, or -1 when all of them are selected
    */
    DoomViewerVertexSelection(const String& inLump, long inVertex);

    const String& getLump() const;
    long getVertex() const;
};

inline DoomViewerVertexSelection::DoomViewerVertexSelection(
    const String& inLump, long inVertex)
    : lump(inLump), vertex(inVertex)
{
}

inline const String& DoomViewerVertexSelection::getLump() const
{
    return lump;
}

inline long DoomViewerVertexSelection::getVertex() const
{
    return vertex;
}

#endif
