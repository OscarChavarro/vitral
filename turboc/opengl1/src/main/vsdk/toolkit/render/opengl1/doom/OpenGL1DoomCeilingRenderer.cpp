#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomCeilingRenderer.h"

OpenGL1DoomCeilingRenderer::OpenGL1DoomCeilingRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                       const DoomMapDynamicState &inState,
                                                       const DoomBspLeafPolygons &inPolygons,
                                                       OpenGL1DoomImageRenderer &inImages,
                                                       const ArrayList<BOOLEAN> &movable,
                                                       OpenGL1ChainedRenderer *inNext)
    : OpenGL1DoomFlatRenderer(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface::CEILING,
                              ColorRgb(0.75, 0.8, 1.0), inNext)
{
}
