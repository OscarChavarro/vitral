#ifndef __OPN_GL_1_DOOM_PICTURE__
#define __OPN_GL_1_DOOM_PICTURE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.txx"

class DoomPicture;
class RGBColorPalette;
class RGBImageUncompressed;

/**
Draws pictures of the Doom engine in rectangles of a viewport, as part of a
HUD: their texels are squares, without interpolation, in the colors of a
palette, black where they are transparent. It keeps the image of each picture
until another palette is used or `releaseImages` is called. The state of
OpenGL it changes is restored. The viewport starts at the lower left corner
of the surface.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomPictureRenderer` of the TypeScript port. The sides of the textures
of OpenGL 1 are powers of two, and VITRAL scales any other image when it
uploads it: here each picture is put, without scaling it, in the lower left
corner of an image of those sides, and only that corner is drawn.
*/
class OpenGL1DoomPictureRenderer {
private:
    /// The palette of the images kept, not owned
    const RGBColorPalette* palette;
    /// The pictures whose RGB images are kept, not owned, and those images, owned, in the same order
    ArrayList<const DoomPicture*> pictures;
    ArrayList<RGBImageUncompressed*> images;

    OpenGL1DoomPictureRenderer(const OpenGL1DoomPictureRenderer& other);
    OpenGL1DoomPictureRenderer& operator=(
        const OpenGL1DoomPictureRenderer& other);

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
    The RGB image of a picture, made once, with the picture in its lower left
    corner and sides that are powers of two; NULL for an empty picture
    */
    RGBImageUncompressed* imageOf(const DoomPicture& picture,
                                  const RGBColorPalette& inPalette);

public:
    OpenGL1DoomPictureRenderer();
    ~OpenGL1DoomPictureRenderer();

    /**
    PRE: an OpenGL 1 context is current, and a picture drawn before is alive
    until `releaseImages`.
    @param picture the picture to draw; an empty one draws nothing
    @param inPalette the colors of its texels
    @param rectangle left, top, right and bottom, in pixels from the upper
    left corner of the viewport
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomPicture& picture, const RGBColorPalette& inPalette,
              const long rectangle[4], int viewportWidth, int viewportHeight);

    /**
    Deletes the images of the pictures and their textures.
    PRE: the OpenGL context that created them is current.
    */
    void releaseImages();
};

#endif
