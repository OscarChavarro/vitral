#ifndef __OPENGL1_DOOM_WALL_RENDERER__
#define __OPENGL1_DOOM_WALL_RENDERER__

#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceRenderer.h"

/**
A link of the chain of renderers of a map of the Doom engine that draws the
walls of its segs (the upper, middle and lower parts that DoomMapSurfaces
makes of them), gray when they have no image. A seg depends on its front
sector and on its back one, and goes with the group of its front sector
when it has one of its own, or else with the group of its back sector.
*/
class OpenGL1DoomWallRenderer : public OpenGL1DoomSurfaceRenderer
{
  protected:
    long getElementCount() const;
    void addSectorsOf(long element, ArrayList<long> &sectors) const;
    DoomMapSurfaces *surfacesOf(const ArrayList<long> &elements) const;

  public:
    /**
    As OpenGL1DoomSurfaceRenderer
    */
    OpenGL1DoomWallRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                            const DoomBspLeafPolygons &inPolygons, OpenGL1DoomImageRenderer &inImages,
                            const ArrayList<BOOLEAN> &movable, OpenGL1ChainedRenderer *inNext);
};

#endif
