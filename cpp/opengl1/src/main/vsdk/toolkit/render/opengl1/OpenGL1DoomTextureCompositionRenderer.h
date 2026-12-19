#ifndef __OPEN_GL_1_DOOM_TEXTURE_COMPOSITION_RENDERER__
#define __OPEN_GL_1_DOOM_TEXTURE_COMPOSITION_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomPictureRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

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
the OpenGL 1 fixed function pipeline.
*/
class OpenGL1DoomTextureCompositionRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer frameRenderer;
    OpenGL1DoomPictureRenderer pictureRenderer;
    Gizmo2DDrawList list;
    /// The places (owned) of the last composition (not owned), kept while it and the size of the viewport are the same
    const DoomTextureComposition* composition;
    DoomTextureCompositionLayout* layout;
    int layoutWidth;
    int layoutHeight;

    OpenGL1DoomTextureCompositionRenderer(
        const OpenGL1DoomTextureCompositionRenderer& other);
    OpenGL1DoomTextureCompositionRenderer& operator=(
        const OpenGL1DoomTextureCompositionRenderer& other);

public:
    /**
    @param provider rasterizer of the labels (not owned)
    */
    explicit OpenGL1DoomTextureCompositionRenderer(
        LabelImageProvider* provider);
    ~OpenGL1DoomTextureCompositionRenderer();

    /**
    PRE: an OpenGL 1 context is current.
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
