#ifndef __OPN_GL_1_DOOM_TEXTURE_LUMP__
#define __OPN_GL_1_DOOM_TEXTURE_LUMP__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomPictureRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomTextureLump;
class LabelImageProvider;
class RGBColorPalette;

/**
The OpenGL 1 member of the family of the `DoomTextureLumpRenderer`s.

Draws a `DoomTextureLump` over a viewport, as a HUD, where
`DoomTextureLumpPainter` places it: its picture at its own size (a texel is a
pixel) in the upper right corner with its labels, when it is animated its
animation playing under it, and the same picture enlarged by a whole factor
in the room at the left of them. The texels are drawn as squares, without
interpolation, in the colors of a palette, black where they are transparent.
The viewport starts at the lower left corner of the surface.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomTextureLumpRenderer` of the TypeScript port. The RGB image of each
picture is kept, for the address of the picture: release them
(disposeGlResources) before the texture is deleted.
*/
class OpenGL1DoomTextureLumpRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer frameRenderer;
    OpenGL1DoomPictureRenderer pictureRenderer;
    Gizmo2DDrawList list;
    /// The texture of the images kept, not owned
    const DoomTextureLump* texture;

    OpenGL1DoomTextureLumpRenderer(
        const OpenGL1DoomTextureLumpRenderer& other);
    OpenGL1DoomTextureLumpRenderer& operator=(
        const OpenGL1DoomTextureLumpRenderer& other);

public:
    /**
    @param provider rasterizer of the labels (not owned)
    */
    explicit OpenGL1DoomTextureLumpRenderer(LabelImageProvider* provider);

    /**
    PRE: an OpenGL 1 context is current.
    @param texture the texture to draw
    @param palette the colors of its texels
    @param tic the tic of its animation, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomTextureLump& texture, const RGBColorPalette& palette,
              long tic, int viewportWidth, int viewportHeight);

    /**
    Deletes the textures of the pictures and of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
