#ifndef __OPENGL4_DOOM_CEILING_RENDERER__
#define __OPENGL4_DOOM_CEILING_RENDERER__

#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomFlatRenderer.h"

/**
A link of the chain of renderers of a map of the Doom engine that draws its
ceilings, blue when they have no image
*/
class OpenGL4DoomCeilingRenderer : public OpenGL4DoomFlatRenderer
{
  public:
    /**
    As OpenGL4DoomSurfaceRenderer
    */
    OpenGL4DoomCeilingRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                               const DoomBspLeafPolygons &inPolygons, OpenGL4DoomImageRenderer &inImages,
                               const java::ArrayList<bool> &movable, OpenGL4ChainedRenderer *inNext);
};

#endif
