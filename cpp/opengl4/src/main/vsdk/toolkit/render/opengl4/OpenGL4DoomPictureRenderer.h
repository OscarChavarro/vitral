#ifndef __OPEN_GL_4_DOOM_PICTURE_RENDERER__
#define __OPEN_GL_4_DOOM_PICTURE_RENDERER__

#include "java/util/ArrayList.txx"

class DoomPicture;
class RGBColorPalette;
class RGBImageUncompressed;

/**
Draws pictures of the Doom engine in rectangles of a viewport, as part of a
HUD: their texels are squares, without interpolation, in the colors of a
palette, black where they are transparent. It keeps the image of each picture
until another palette is used or `releaseImages` is called. The state of
OpenGL it changes is restored.

C++ counterpart of TypeScript's `WebGLDoomPictureRenderer`, with the GL4
core pipeline.
*/
class OpenGL4DoomPictureRenderer {
private:
    /// The palette of the images kept (not owned)
    const RGBColorPalette* palette;
    /// The pictures whose RGB images are kept (not owned), and those images (owned), in the same order
    java::ArrayList<const DoomPicture*> pictures;
    java::ArrayList<RGBImageUncompressed*> images;

    /**
    The RGB image of a picture, made once; null for an empty picture
    */
    RGBImageUncompressed* imageOf(const DoomPicture& picture,
                                  const RGBColorPalette& inPalette);

    OpenGL4DoomPictureRenderer(const OpenGL4DoomPictureRenderer& other);
    OpenGL4DoomPictureRenderer& operator=(const OpenGL4DoomPictureRenderer& other);

public:
    OpenGL4DoomPictureRenderer();
    ~OpenGL4DoomPictureRenderer();

    /**
    PRE: an OpenGL 4 context is current, and a picture drawn before is alive
    until `releaseImages`.
    @param picture the picture to draw; an empty one draws nothing
    @param inPalette the colors of its texels
    @param rectangle left, top, right and bottom, in pixels from the upper
    left corner of the viewport
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    void draw(const DoomPicture& picture, const RGBColorPalette& inPalette,
              const int rectangle[4], int viewportWidth, int viewportHeight);

    /**
    Deletes the images of the pictures and their textures.
    PRE: the OpenGL context that created them is current.
    */
    void releaseImages();
};

#endif
