#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomFlatRenderer.h"

OpenGL1DoomFlatRenderer::OpenGL1DoomFlatRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                 const DoomMapDynamicState &inState,
                                                 const DoomBspLeafPolygons &inPolygons,
                                                 OpenGL1DoomImageRenderer &inImages,
                                                 const ArrayList<BOOLEAN> &movable, long inKind,
                                                 const ColorRgb &inTint, OpenGL1ChainedRenderer *inNext)
    : OpenGL1DoomSurfaceRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, inKind, inTint, inNext)
{
    buildAll();
}

long OpenGL1DoomFlatRenderer::getElementCount() const
{
    return ((long)(getMap().getLeaves().size()));
}

void OpenGL1DoomFlatRenderer::addSectorsOf(long element, ArrayList<long> &sectors) const
{
    sectors.add(getMap().getLeafSector(element));
}

DoomMapSurfaces *OpenGL1DoomFlatRenderer::surfacesOf(const ArrayList<long> &elements) const
{
    return buildSurfaces(elements, ArrayList<long>());
}
