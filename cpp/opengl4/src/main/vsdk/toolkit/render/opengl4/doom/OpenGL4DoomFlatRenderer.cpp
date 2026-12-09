#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomFlatRenderer.h"

OpenGL4DoomFlatRenderer::OpenGL4DoomFlatRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                 const DoomMapDynamicState &inState,
                                                 const DoomBspLeafPolygons &inPolygons,
                                                 OpenGL4DoomImageRenderer &inImages,
                                                 const java::ArrayList<bool> &movable, int inKind,
                                                 const ColorRgb &inTint, OpenGL4ChainedRenderer *inNext)
    : OpenGL4DoomSurfaceRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, inKind, inTint, inNext)
{
    buildAll();
}

int OpenGL4DoomFlatRenderer::getElementCount() const
{
    return static_cast<int>(getMap().getLeaves().size());
}

void OpenGL4DoomFlatRenderer::addSectorsOf(int element, java::ArrayList<int> &sectors) const
{
    sectors.add(getMap().getLeafSector(element));
}

DoomMapSurfaces *OpenGL4DoomFlatRenderer::surfacesOf(const java::ArrayList<int> &elements) const
{
    return buildSurfaces(elements, java::ArrayList<int>());
}
