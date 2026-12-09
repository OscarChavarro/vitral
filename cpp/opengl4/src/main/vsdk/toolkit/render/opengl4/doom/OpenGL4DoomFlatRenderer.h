#ifndef __OPENGL4_DOOM_FLAT_RENDERER__
#define __OPENGL4_DOOM_FLAT_RENDERER__

#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceRenderer.h"

/**
A link of the chain of renderers of a map of the Doom engine that draws the
flats of one kind (floors or ceilings) of its sub sectors: the convex
polygon of each sub sector (DoomBspLeafPolygons) at the height of its
sector. A sub sector depends on its sector only.
*/
class OpenGL4DoomFlatRenderer : public OpenGL4DoomSurfaceRenderer
{
  protected:
    /**
    The renderer of the flats of a kind (DoomSurface::FLOOR or CEILING), as OpenGL4DoomSurfaceRenderer
    */
    OpenGL4DoomFlatRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                            const DoomBspLeafPolygons &inPolygons, OpenGL4DoomImageRenderer &inImages,
                            const java::ArrayList<bool> &movable, int inKind, const ColorRgb &inTint,
                            OpenGL4ChainedRenderer *inNext);

    int getElementCount() const override;
    void addSectorsOf(int element, java::ArrayList<int> &sectors) const override;
    DoomMapSurfaces *surfacesOf(const java::ArrayList<int> &elements) const override;
};

#endif
