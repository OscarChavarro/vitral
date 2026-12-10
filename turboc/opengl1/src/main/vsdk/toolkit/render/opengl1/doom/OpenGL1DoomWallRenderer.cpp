#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomWallRenderer.h"

OpenGL1DoomWallRenderer::OpenGL1DoomWallRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                 const DoomMapDynamicState &inState,
                                                 const DoomBspLeafPolygons &inPolygons,
                                                 OpenGL1DoomImageRenderer &inImages,
                                                 const ArrayList<BOOLEAN> &movable, OpenGL1ChainedRenderer *inNext)
    : OpenGL1DoomSurfaceRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface::WALL,
                                 ColorRgb(0.9, 0.9, 0.9), inNext)
{
    buildAll();
}

long OpenGL1DoomWallRenderer::getElementCount() const
{
    return ((long)(getMap().getLineSegments().size()));
}

void OpenGL1DoomWallRenderer::addSectorsOf(long element, ArrayList<long> &sectors) const
{
    sectors.add(getMap().getLineSegmentFrontSector(element));
    sectors.add(getMap().getLineSegmentBackSector(element));
}

DoomMapSurfaces *OpenGL1DoomWallRenderer::surfacesOf(const ArrayList<long> &elements) const
{
    return buildSurfaces(ArrayList<long>(), elements);
}
