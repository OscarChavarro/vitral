#ifndef __OPEN_GL_4_DOOM_COLOR_MAP_RENDERER__
#define __OPEN_GL_4_DOOM_COLOR_MAP_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class DoomColorMap;
class LabelImageProvider;
class RGBColorPalette;

/**
Draws a `DoomColorMap` over a viewport, as a HUD: the bars of
`DoomColorMapPainter` (a palette A, the palette B that the map gives it, and
"A", a hollow arrow and "B" over them), drawn by
`OpenGL4Gizmo2DDrawListRenderer` with the GL4 core pipeline. The state of
OpenGL it changes is restored.

C++ counterpart of Java's
`vsdk.toolkit.render.jogl.Jogl4DoomColorMapRenderer`.
*/
class OpenGL4DoomColorMapRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer listRenderer;
    Gizmo2DDrawList list;

    OpenGL4DoomColorMapRenderer(const OpenGL4DoomColorMapRenderer& other);
    OpenGL4DoomColorMapRenderer& operator=(
        const OpenGL4DoomColorMapRenderer& other);

public:
    /**
    @param provider rasterizer of the letters A and B (not owned)
    */
    explicit OpenGL4DoomColorMapRenderer(LabelImageProvider* provider);

    /**
    @param original the palette A (one of PLAYPAL)
    @param map the light map applied to it
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const RGBColorPalette* original, const DoomColorMap& map,
              int viewportStartX, int viewportStartY, int viewportWidth,
              int viewportHeight);

    /**
    Deletes the textures of the letters.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
