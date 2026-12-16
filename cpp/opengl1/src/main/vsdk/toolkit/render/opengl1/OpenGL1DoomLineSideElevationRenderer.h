#ifndef __OPEN_GL_1_DOOM_LINE_SIDE_ELEVATION_RENDERER__
#define __OPEN_GL_1_DOOM_LINE_SIDE_ELEVATION_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomLineSideElevation;
class LabelImageProvider;
class OpenGL1DoomImageRenderer;

/**
Draws a `DoomLineSideElevation` over a viewport, as a HUD: the wall of an
oriented edge of a map of the Doom engine seen from the front, where
`DoomLineSideElevationPainter` places it, with the images of the renderer of
the map (`OpenGL1DoomImageRenderer`) at a tic of their animations. The texels
are drawn as squares, without interpolation. The viewport starts at the lower
left corner of the surface. The state of OpenGL it changes is restored.

C++ counterpart of TypeScript's `WebGLDoomLineSideElevationRenderer`, with the
OpenGL 1 fixed function pipeline.
*/
class OpenGL1DoomLineSideElevationRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer backgroundRenderer;
    OpenGL1Gizmo2DDrawListRenderer frameRenderer;
    Gizmo2DDrawList list;

    static void drawParts(const DoomLineSideElevation& elevation,
                          OpenGL1DoomImageRenderer& images, int tic,
                          int viewportWidth, int viewportHeight);

    OpenGL1DoomLineSideElevationRenderer(
        const OpenGL1DoomLineSideElevationRenderer& other);
    OpenGL1DoomLineSideElevationRenderer& operator=(
        const OpenGL1DoomLineSideElevationRenderer& other);

public:
    /**
    @param provider rasterizer of the name of the edge (not owned)
    */
    explicit OpenGL1DoomLineSideElevationRenderer(LabelImageProvider* provider);

    /**
    PRE: an OpenGL 1 context is current.
    @param elevation the wall of the edge
    @param images the images of the map of the edge
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomLineSideElevation& elevation,
              OpenGL1DoomImageRenderer& images, int tic, int viewportWidth,
              int viewportHeight);

    /**
    Deletes the textures of the names.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
