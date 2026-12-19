#ifndef __OPN_GL_1_DOOM_TEXTURE_LUMP__
#define __OPN_GL_1_DOOM_TEXTURE_LUMP__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class DoomPicture;
class DoomTextureLump;
class LabelImageProvider;
class RGBColorPalette;
class RGBImageUncompressed;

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
`WebGLDoomTextureLumpRenderer` of the TypeScript port. The sides of the
textures of OpenGL 1 are powers of two, and VITRAL scales any other image when
it uploads it: here each picture is put, without scaling it, in the lower left
corner of an image of those sides, and only that corner is drawn. The RGB
image of each picture is kept, for the address of the picture: release them
(disposeGlResources) before the texture is deleted.
*/
class OpenGL1DoomTextureLumpRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer frameRenderer;
    Gizmo2DDrawList list;
    /// The texture and the palette of the images kept, not owned
    const DoomTextureLump* texture;
    const RGBColorPalette* palette;
    /// The pictures of the texture, not owned, and the RGB image of each one, owned
    ArrayList<const DoomPicture*> pictures;
    ArrayList<RGBImageUncompressed*> images;

    OpenGL1DoomTextureLumpRenderer(
        const OpenGL1DoomTextureLumpRenderer& other);
    OpenGL1DoomTextureLumpRenderer& operator=(
        const OpenGL1DoomTextureLumpRenderer& other);

    /**
    The smallest power of two that is not less than a size
    */
    static int powerOfTwoFor(int size);

    /**
    An image with its sides enlarged to powers of two, with the given one in
    its lower left corner and black in the rest; owned by the caller
    */
    static RGBImageUncompressed* enlargeToPowersOfTwo(
        const RGBImageUncompressed& image);

    /**
    The RGB image of a picture of the texture, made once, with the picture in
    its lower left corner and sides that are powers of two; NULL for an empty
    picture
    */
    RGBImageUncompressed* imageOf(const DoomPicture& picture);
    void drawPicture(const DoomPicture& picture, const long rectangle[4],
                     int viewportWidth, int viewportHeight);
    void releaseImages();

public:
    /**
    @param provider rasterizer of the labels (not owned)
    */
    explicit OpenGL1DoomTextureLumpRenderer(LabelImageProvider* provider);
    ~OpenGL1DoomTextureLumpRenderer();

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
