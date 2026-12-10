#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomFloorRenderer.h"

OpenGL1DoomFloorRenderer::OpenGL1DoomFloorRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                   const DoomMapDynamicState &inState,
                                                   const DoomBspLeafPolygons &inPolygons,
                                                   OpenGL1DoomImageRenderer &inImages,
                                                   const ArrayList<BOOLEAN> &movable, OpenGL1ChainedRenderer *inNext)
    : OpenGL1DoomFlatRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface::FLOOR,
                              ColorRgb(1.0, 0.85, 0.7), inNext)
{
}
