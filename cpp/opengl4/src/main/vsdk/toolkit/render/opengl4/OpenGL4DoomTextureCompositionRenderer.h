#ifndef __OPEN_GL_4_DOOM_TEXTURE_COMPOSITION_RENDERER__
#define __OPEN_GL_4_DOOM_TEXTURE_COMPOSITION_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomPictureRenderer.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class DoomTextureComposition;
class DoomTextureCompositionLayout;
class LabelImageProvider;
class RGBColorPalette;

/**
Draws a `DoomTextureComposition` over a viewport, as a HUD: the wall texture
and its patches taken apart, where `DoomTextureCompositionLayout` places them,
with the frames and the labels of `DoomTextureCompositionPainter`. The
viewport starts at the lower left corner of the surface. The state of OpenGL
it changes is restored.

C++ counterpart of TypeScript's `WebGLDoomTextureCompositionRenderer`, with
the GL4 core pipeline.
*/
class OpenGL4DoomTextureCompositionRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer frameRenderer;
    OpenGL4DoomPictureRenderer pictureRenderer;
    Gizmo2DDrawList list;
    /// The places (owned) of the last composition (not owned), kept while it and the size of the viewport are the same
    const DoomTextureComposition* composition;
    DoomTextureCompositionLayout* layout;
    int layoutWidth;
    int layoutHeight;

    OpenGL4DoomTextureCompositionRenderer(
        const OpenGL4DoomTextureCompositionRenderer& other);
    OpenGL4DoomTextureCompositionRenderer& operator=(
        const OpenGL4DoomTextureCompositionRenderer& other);

public:
    /**
    @param provider rasterizer of the labels (not owned)
    */
    explicit OpenGL4DoomTextureCompositionRenderer(
        LabelImageProvider* provider);
    ~OpenGL4DoomTextureCompositionRenderer();

    /**
    PRE: an OpenGL 4 context is current.
    @param inComposition the texture to draw
    @param palette the colors of its texels
    @param selectedPatch the patch to highlight, or -1 for none
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomTextureComposition& inComposition,
              const RGBColorPalette& palette, int selectedPatch,
              int viewportWidth, int viewportHeight);

    /**
    Deletes the textures of the pictures and of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
