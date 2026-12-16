#ifndef __OPN_GL_1_DOOM_SIDE_ELV_RNDR__
#define __OPN_GL_1_DOOM_SIDE_ELV_RNDR__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomLineSideElevation;
class LabelImageProvider;
class OpenGL1DoomImageRenderer;

/**
The OpenGL 1 member of the family of the `DoomLineSideElevationRenderer`s.

Draws a `DoomLineSideElevation` over a viewport, as a HUD: the wall of an
oriented edge of a map of the Doom engine seen from the front, where
`DoomLineSideElevationPainter` places it, with the images of the renderer of
the map (`OpenGL1DoomImageRenderer`) at a tic of their animations. The texels
are drawn as squares, without interpolation. The viewport starts at the lower
left corner of the surface.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomLineSideElevationRenderer` of the TypeScript port. An image whose
sides are not powers of two was scaled when VITRAL uploaded it (OpenGL 1 has
no other textures), so the texels drawn are those of the scaled image.
*/
class OpenGL1DoomLineSideElevationRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer backgroundRenderer;
    OpenGL1Gizmo2DDrawListRenderer frameRenderer;
    Gizmo2DDrawList list;

    OpenGL1DoomLineSideElevationRenderer(
        const OpenGL1DoomLineSideElevationRenderer& other);
    OpenGL1DoomLineSideElevationRenderer& operator=(
        const OpenGL1DoomLineSideElevationRenderer& other);

    static void drawParts(const DoomLineSideElevation& elevation,
                          OpenGL1DoomImageRenderer& images, long tic,
                          int viewportWidth, int viewportHeight);

public:
    /**
    @param provider rasterizer of the name of the edge (not owned)
    */
    explicit OpenGL1DoomLineSideElevationRenderer(
        LabelImageProvider* provider);

    /**
    PRE: an OpenGL 1 context is current.
    @param elevation the wall of the edge
    @param images the images of the map of the edge
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomLineSideElevation& elevation,
              OpenGL1DoomImageRenderer& images, long tic,
              int viewportWidth, int viewportHeight);

    /**
    Deletes the textures of the names.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
