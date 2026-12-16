#ifndef __OPENGL1_DOOM_IMAGE_RENDERER__
#define __OPENGL1_DOOM_IMAGE_RENDERER__

#include "java/util/ArrayList.txx"

class DoomMapMedia;
class DoomSurface;
class RGBImageUncompressed;
class String;

/**
The images of a map of the Doom engine for the OpenGL 1 renderers of
VITRAL: an RGB copy of each wall texture and then of each flat of its media
(DoomMapMedia), numbered in that order, and their upload as textures that
repeat, as the engine repeats them (VITRAL uploads them clamped to the edge).
An image that is a frame of an animation gives way to the other frames with
the tics (frameAt).
The GPU copies are kept by VITRAL (see OpenGL1DoomRenderer::dispose).
*/
class OpenGL1DoomImageRenderer
{
  private:
    const DoomMapMedia &media;
    // Null for a texture or a flat that the WAD has not
    ArrayList<RGBImageUncompressed *> images;
    // Whether each image was made to repeat on the GPU
    ArrayList<BOOLEAN> repeated;
    // The numbers of the images that take turns from each one, itself first; empty when it is not animated
    ArrayList<ArrayList<long> > frames;
    ArrayList<long> ticsPerFrame;

    void addFrames(long image);

    OpenGL1DoomImageRenderer(const OpenGL1DoomImageRenderer &other);
    OpenGL1DoomImageRenderer &operator=(const OpenGL1DoomImageRenderer &other);

  public:
    /**
    The images of a media, which must outlive the renderer
    */
    explicit OpenGL1DoomImageRenderer(const DoomMapMedia &inMedia);
    ~OpenGL1DoomImageRenderer();

    long getImageCount() const;
    const RGBImageUncompressed *getImage(long image) const;
    /**
    The number of the image of a surface, or -1 when it has none or the WAD has not it
    */
    long imageOf(const DoomSurface &surface) const;
    /**
    The number of the image of a flat or of a wall texture, or -1 when the WAD has not it
    */
    long indexOf(const String &name, BOOLEAN flat) const;
    /**
    The image that the places with an image show at a tic, from 0: the image itself when it is not animated. The
    frames of an animation have the same size, as those of the games
    */
    long frameAt(long image, long tic) const;
    /**
    Uploads the image, the first time, and makes it repeat; the image, or null when it cannot be drawn. PRE: an
    OpenGL 1 context is current.
    */
    RGBImageUncompressed *activate(long image);
};

inline long OpenGL1DoomImageRenderer::getImageCount() const
{
    return ((long)(images.size()));
}

/**
The image of a number, or null
*/
inline const RGBImageUncompressed *OpenGL1DoomImageRenderer::getImage(long image) const
{
    return image < 0 ? NULL : images.get(image);
}

#endif
