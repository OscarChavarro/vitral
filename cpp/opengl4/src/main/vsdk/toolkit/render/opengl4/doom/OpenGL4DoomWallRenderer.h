#ifndef __OPENGL4_DOOM_WALL_RENDERER__
#define __OPENGL4_DOOM_WALL_RENDERER__

#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceRenderer.h"

/**
A link of the chain of renderers of a map of the Doom engine that draws the
walls of its segs (the upper, middle and lower parts that DoomMapSurfaces
makes of them), gray when they have no image. A seg depends on its front
sector and on its back one, and goes with the group of its front sector
when it has one of its own, or else with the group of its back sector.
*/
class OpenGL4DoomWallRenderer : public OpenGL4DoomSurfaceRenderer
{
  protected:
    int getElementCount() const override;
    void addSectorsOf(int element, java::ArrayList<int> &sectors) const override;
    DoomMapSurfaces *surfacesOf(const java::ArrayList<int> &elements) const override;

  public:
    /**
    As OpenGL4DoomSurfaceRenderer
    */
    OpenGL4DoomWallRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                            const DoomBspLeafPolygons &inPolygons, OpenGL4DoomImageRenderer &inImages,
                            const java::ArrayList<bool> &movable, OpenGL4ChainedRenderer *inNext);
};

#endif
