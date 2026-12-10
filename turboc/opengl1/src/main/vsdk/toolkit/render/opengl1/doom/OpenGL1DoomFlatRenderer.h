#ifndef __OPENGL1_DOOM_FLAT_RENDERER__
#define __OPENGL1_DOOM_FLAT_RENDERER__

#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceRenderer.h"

/**
A link of the chain of renderers of a map of the Doom engine that draws the
flats of one kind (floors or ceilings) of its sub sectors: the convex
polygon of each sub sector (DoomBspLeafPolygons) at the height of its
sector. A sub sector depends on its sector only.
*/
class OpenGL1DoomFlatRenderer : public OpenGL1DoomSurfaceRenderer
{
  protected:
    /**
    The renderer of the flats of a kind (DoomSurface::FLOOR or CEILING), as OpenGL1DoomSurfaceRenderer
    */
    OpenGL1DoomFlatRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                            const DoomBspLeafPolygons &inPolygons, OpenGL1DoomImageRenderer &inImages,
                            const ArrayList<BOOLEAN> &movable, long inKind, const ColorRgb &inTint,
                            OpenGL1ChainedRenderer *inNext);

    long getElementCount() const;
    void addSectorsOf(long element, ArrayList<long> &sectors) const;
    DoomMapSurfaces *surfacesOf(const ArrayList<long> &elements) const;
};

#endif
