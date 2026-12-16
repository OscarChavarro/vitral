#ifndef __OPEN_GL_4_DOOM_LINE_SIDE_ELEVATION_RENDERER__
#define __OPEN_GL_4_DOOM_LINE_SIDE_ELEVATION_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class DoomLineSideElevation;
class LabelImageProvider;
class OpenGL4DoomImageRenderer;

/**
Draws a `DoomLineSideElevation` over a viewport, as a HUD: the wall of an
oriented edge of a map of the Doom engine seen from the front, where
`DoomLineSideElevationPainter` places it, with the images of the renderer of
the map (`OpenGL4DoomImageRenderer`) at a tic of their animations. The texels
are drawn as squares, without interpolation. The viewport starts at the lower
left corner of the surface. The state of OpenGL it changes is restored.

C++ counterpart of TypeScript's `WebGLDoomLineSideElevationRenderer`, with the
GL4 core pipeline.
*/
class OpenGL4DoomLineSideElevationRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer backgroundRenderer;
    OpenGL4Gizmo2DDrawListRenderer frameRenderer;
    Gizmo2DDrawList list;

    static void drawParts(const DoomLineSideElevation& elevation,
                          OpenGL4DoomImageRenderer& images, int tic,
                          int viewportWidth, int viewportHeight);

    OpenGL4DoomLineSideElevationRenderer(
        const OpenGL4DoomLineSideElevationRenderer& other);
    OpenGL4DoomLineSideElevationRenderer& operator=(
        const OpenGL4DoomLineSideElevationRenderer& other);

public:
    /**
    @param provider rasterizer of the name of the edge (not owned)
    */
    explicit OpenGL4DoomLineSideElevationRenderer(LabelImageProvider* provider);

    /**
    PRE: an OpenGL 4 context is current.
    @param elevation the wall of the edge
    @param images the images of the map of the edge
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomLineSideElevation& elevation,
              OpenGL4DoomImageRenderer& images, int tic, int viewportWidth,
              int viewportHeight);

    /**
    Deletes the textures of the names.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
