#ifndef __OPEN_GL_1_DOOM_TEXTURE_LUMP_RENDERER__
#define __OPEN_GL_1_DOOM_TEXTURE_LUMP_RENDERER__

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomPictureRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomTextureLump;
class LabelImageProvider;
class RGBColorPalette;

/**
Draws a `DoomTextureLump` over a viewport, as a HUD, where
`DoomTextureLumpPainter` places it: its picture at its own size (a texel is a
pixel) in the upper right corner with its labels, when it is animated its
animation playing under it, and the same picture enlarged by a whole factor in
the room at the left of them. The texels are drawn as squares, without
interpolation, in the colors of a palette, black where they are transparent.
The viewport starts at the lower left corner of the surface. The state of
OpenGL it changes is restored.

C++ counterpart of TypeScript's `WebGLDoomTextureLumpRenderer`, with the OpenGL 1
fixed function pipeline.
*/
class OpenGL1DoomTextureLumpRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer frameRenderer;
    Gizmo2DDrawList list;
    OpenGL1DoomPictureRenderer pictureRenderer;
    /// The texture whose images are kept (not owned)
    const DoomTextureLump* texture;

    OpenGL1DoomTextureLumpRenderer(const OpenGL1DoomTextureLumpRenderer& other);
    OpenGL1DoomTextureLumpRenderer& operator=(
        const OpenGL1DoomTextureLumpRenderer& other);

public:
    /**
    @param provider rasterizer of the labels (not owned)
    */
    explicit OpenGL1DoomTextureLumpRenderer(LabelImageProvider* provider);

    /**
    PRE: an OpenGL 1 context is current.
    @param inTexture the texture to draw
    @param inPalette the colors of its texels
    @param tic the tic of its animation, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomTextureLump& inTexture, const RGBColorPalette& inPalette,
              long long tic, int viewportWidth, int viewportHeight);

    /**
    Deletes the textures of the images and of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
