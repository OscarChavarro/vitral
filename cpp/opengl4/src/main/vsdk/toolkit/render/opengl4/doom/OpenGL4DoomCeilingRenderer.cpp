#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomCeilingRenderer.h"

OpenGL4DoomCeilingRenderer::OpenGL4DoomCeilingRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                       const DoomMapDynamicState &inState,
                                                       const DoomBspLeafPolygons &inPolygons,
                                                       OpenGL4DoomImageRenderer &inImages,
                                                       const java::ArrayList<bool> &movable,
                                                       OpenGL4ChainedRenderer *inNext)
    : OpenGL4DoomFlatRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface::CEILING,
                              ColorRgb(0.75, 0.8, 1.0), inNext)
{
}
