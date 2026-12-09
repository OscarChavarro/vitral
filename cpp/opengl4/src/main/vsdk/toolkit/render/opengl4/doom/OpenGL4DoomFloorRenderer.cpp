#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomFloorRenderer.h"

OpenGL4DoomFloorRenderer::OpenGL4DoomFloorRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                   const DoomMapDynamicState &inState,
                                                   const DoomBspLeafPolygons &inPolygons,
                                                   OpenGL4DoomImageRenderer &inImages,
                                                   const java::ArrayList<bool> &movable, OpenGL4ChainedRenderer *inNext)
    : OpenGL4DoomFlatRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface::FLOOR,
                              ColorRgb(1.0, 0.85, 0.7), inNext)
{
}
