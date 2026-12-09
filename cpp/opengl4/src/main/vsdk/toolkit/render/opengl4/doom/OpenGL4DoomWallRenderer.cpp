#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomWallRenderer.h"

OpenGL4DoomWallRenderer::OpenGL4DoomWallRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                 const DoomMapDynamicState &inState,
                                                 const DoomBspLeafPolygons &inPolygons,
                                                 OpenGL4DoomImageRenderer &inImages,
                                                 const java::ArrayList<bool> &movable, OpenGL4ChainedRenderer *inNext)
    : OpenGL4DoomSurfaceRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface::WALL,
                                 ColorRgb(0.9, 0.9, 0.9), inNext)
{
    buildAll();
}

int OpenGL4DoomWallRenderer::getElementCount() const
{
    return static_cast<int>(getMap().getLineSegments().size());
}

void OpenGL4DoomWallRenderer::addSectorsOf(int element, java::ArrayList<int> &sectors) const
{
    sectors.add(getMap().getLineSegmentFrontSector(element));
    sectors.add(getMap().getLineSegmentBackSector(element));
}

DoomMapSurfaces *OpenGL4DoomWallRenderer::surfacesOf(const java::ArrayList<int> &elements) const
{
    return buildSurfaces(java::ArrayList<int>(), elements);
}
