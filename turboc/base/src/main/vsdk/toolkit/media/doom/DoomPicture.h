#ifndef __VSDK_DOOM_PICTURE__
#define __VSDK_DOOM_PICTURE__

#include "java/util/ArrayList.txx"

class RGBColorPalette;
class RGBImageUncompressed;
class RGBAImageUncompressed;

/**
An image of the Doom engine: a patch, a flat, a sprite or a texture made of
patches. Each texel is an index in the palette, or is transparent. The
offsets place a patch or a sprite from its origin (the engine draws a patch
at x - leftOffset, y - topOffset); they are 0 for flats and textures.

Rows go from the top: the texel (x, y) is at y * width + x.
*/
class DoomPicture
{
  private:
    long width;
    long height;
    long leftOffset;
    long topOffset;
    ArrayList<unsigned char> indexes;
    // 1 for an opaque texel, 0 for a transparent one
    ArrayList<unsigned char> opaque;

    /// BORROW: `rgbRef`: valid during the call; never deleted here.
    static void paletteBytes(const RGBColorPalette &palette, unsigned char *rgbRef);

  public:
    /**
    An empty picture, of 0 x 0 texels
    */
    DoomPicture();
    /**
    indexes and opaque have width * height values
    */
    DoomPicture(long inWidth, long inHeight, long inLeftOffset, long inTopOffset,
                const ArrayList<unsigned char> &inIndexes, const ArrayList<unsigned char> &inOpaque);

    long getWidth() const;
    long getHeight() const;
    long getLeftOffset() const;
    long getTopOffset() const;
    BOOLEAN isEmpty() const;
    long getIndex(long x, long y) const;
    BOOLEAN isOpaque(long x, long y) const;
    /**
    Whether some texel is transparent
    */
    BOOLEAN hasTransparency() const;

    /**
    The colors of the texels in the palette, black where they are transparent; owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed *exportToRgbImage(const RGBColorPalette &palette) const;

    /**
    The colors of the texels in the palette, with an alpha of 0 where they are transparent and of 255 elsewhere;
    owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed *exportToRgbaImage(const RGBColorPalette &palette) const;
};

inline long DoomPicture::getWidth() const
{
    return width;
}

inline long DoomPicture::getHeight() const
{
    return height;
}

inline long DoomPicture::getLeftOffset() const
{
    return leftOffset;
}

inline long DoomPicture::getTopOffset() const
{
    return topOffset;
}

inline BOOLEAN DoomPicture::isEmpty() const
{
    return width == 0 || height == 0;
}

inline long DoomPicture::getIndex(long x, long y) const
{
    return indexes.get(y * width + x);
}

inline BOOLEAN DoomPicture::isOpaque(long x, long y) const
{
    return opaque.get(y * width + x) != 0;
}

#endif
