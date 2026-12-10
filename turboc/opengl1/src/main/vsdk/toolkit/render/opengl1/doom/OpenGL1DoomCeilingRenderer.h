#ifndef __OPENGL1_DOOM_CEILING_RENDER__
#define __OPENGL1_DOOM_CEILING_RENDER__

#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomFlatRenderer.h"

/**
A link of the chain of renderers of a map of the Doom engine that draws its
ceilings, blue when they have no image
*/
class OpenGL1DoomCeilingRenderer : public OpenGL1DoomFlatRenderer
{
  public:
    /**
    As OpenGL1DoomSurfaceRenderer
    */
    OpenGL1DoomCeilingRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                               const DoomBspLeafPolygons &inPolygons, OpenGL1DoomImageRenderer &inImages,
                               const ArrayList<BOOLEAN> &movable, OpenGL1ChainedRenderer *inNext);
};

#endif
