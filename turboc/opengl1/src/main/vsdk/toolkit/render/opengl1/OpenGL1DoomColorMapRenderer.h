#ifndef __OPN_GL_1_DOOM_CLR_MAP_RNDR__
#define __OPN_GL_1_DOOM_CLR_MAP_RNDR__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomColorMap;
class LabelImageProvider;
class RGBColorPalette;

/**
Draws a `DoomColorMap` over a viewport, as a HUD: the bars of
`DoomColorMapPainter` (a palette A, the palette B that the map gives it, and
"A", a hollow arrow and "B" over them), drawn by
`OpenGL1Gizmo2DDrawListRenderer` with the fixed function pipeline. The state
of OpenGL it changes is restored.

C++ port note: counterpart, for the fixed function pipeline, of Java's
`vsdk.toolkit.render.jogl.Jogl4DoomColorMapRenderer`.
*/
class OpenGL1DoomColorMapRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer listRenderer;
    Gizmo2DDrawList list;

    OpenGL1DoomColorMapRenderer(const OpenGL1DoomColorMapRenderer& other);
    OpenGL1DoomColorMapRenderer& operator=(
        const OpenGL1DoomColorMapRenderer& other);

public:
    /**
    @param provider rasterizer of the letters A and B (not owned)
    */
    explicit OpenGL1DoomColorMapRenderer(LabelImageProvider* provider);

    /**
    @param original the palette A (one of PLAYPAL)
    @param map the light map applied to it
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const RGBColorPalette* original, const DoomColorMap* map,
              int viewportStartX, int viewportStartY,
              int viewportWidth, int viewportHeight);

    /**
    Deletes the textures of the letters.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
