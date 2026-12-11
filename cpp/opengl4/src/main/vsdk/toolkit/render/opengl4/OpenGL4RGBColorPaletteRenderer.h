#ifndef __OPEN_GL_4_RGB_COLOR_PALETTE_RENDERER__
#define __OPEN_GL_4_RGB_COLOR_PALETTE_RENDERER__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class LabelImageProvider;
class RGBColorPalette;

/**
Draws an `RGBColorPalette` over a viewport, as a HUD: the bar of
`RGBColorPalettePainter` (one band per color, a white frame, the name of the
palette and, for a selected color, two white triangles that point to it
and its code `#RRGGBB`),
drawn by `OpenGL4Gizmo2DDrawListRenderer` with the GL4 core pipeline. The
state of OpenGL it changes is restored.

C++ counterpart of Java's `vsdk.toolkit.render.jogl.Jogl4RGBColorPaletteRenderer`.
*/
class OpenGL4RGBColorPaletteRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer listRenderer;
    Gizmo2DDrawList list;

    OpenGL4RGBColorPaletteRenderer(const OpenGL4RGBColorPaletteRenderer& other);
    OpenGL4RGBColorPaletteRenderer& operator=(
        const OpenGL4RGBColorPaletteRenderer& other);

public:
    /**
    @param provider rasterizer of the name of the palette and of the code of the color
    (not owned)
    */
    explicit OpenGL4RGBColorPaletteRenderer(LabelImageProvider* provider);

    /**
    @param palette the palette to draw
    @param name the name written over the bar, such as `"palette[0]"`
    @param selectedColor the index of the color the triangles point to, or
    -1 for none
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const RGBColorPalette* palette, const java::String& name,
              int selectedColor, int viewportStartX, int viewportStartY,
              int viewportWidth, int viewportHeight);

    /**
    Deletes the texture of the name.
    PRE: the OpenGL context that created it is current.
    */
    void disposeGlResources();
};

#endif
