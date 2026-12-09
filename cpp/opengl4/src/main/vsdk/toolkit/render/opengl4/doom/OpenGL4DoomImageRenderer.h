#ifndef __OPENGL4_DOOM_IMAGE_RENDERER__
#define __OPENGL4_DOOM_IMAGE_RENDERER__

#include "java/util/ArrayList.txx"

class DoomMapMedia;
class DoomSurface;
class RGBImageUncompressed;

/**
The images of a map of the Doom engine for the OpenGL 4 renderers of
VITRAL: an RGB copy of each wall texture and then of each flat of its media
(DoomMapMedia), numbered in that order, and their upload as textures that
repeat, as the engine repeats them (VITRAL uploads them clamped to the edge).
The GPU copies are kept by VITRAL (see OpenGL4DoomRenderer::dispose).
*/
class OpenGL4DoomImageRenderer
{
  private:
    const DoomMapMedia &media;
    // Null for a texture or a flat that the WAD has not
    java::ArrayList<RGBImageUncompressed *> images;
    // Whether each image was made to repeat on the GPU
    java::ArrayList<bool> repeated;

    OpenGL4DoomImageRenderer(const OpenGL4DoomImageRenderer &other);
    OpenGL4DoomImageRenderer &operator=(const OpenGL4DoomImageRenderer &other);

  public:
    /**
    The images of a media, which must outlive the renderer
    */
    explicit OpenGL4DoomImageRenderer(const DoomMapMedia &inMedia);
    ~OpenGL4DoomImageRenderer();

    int getImageCount() const;
    const RGBImageUncompressed *getImage(int image) const;
    /**
    The number of the image of a surface, or -1 when it has none or the WAD has not it
    */
    int imageOf(const DoomSurface &surface) const;
    /**
    Uploads the image, the first time, and makes it repeat; the image, or null when it cannot be drawn. PRE: an
    OpenGL 4 context is current.
    */
    RGBImageUncompressed *activate(int image);
};

inline int OpenGL4DoomImageRenderer::getImageCount() const
{
    return static_cast<int>(images.size());
}

/**
The image of a number, or null
*/
inline const RGBImageUncompressed *OpenGL4DoomImageRenderer::getImage(int image) const
{
    return image < 0 ? nullptr : images.get(image);
}

#endif
