#ifndef __RGBA_IMAGE_HDR_UNCOMPRESSED__
#define __RGBA_IMAGE_HDR_UNCOMPRESSED__

#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"

/**
Image of four components of 16 bits by pixel. The image only stores the bits:
they are unsigned integers for the solid textures, and half precision floating
point numbers (a sign, 5 bits of exponent and 10 of mantissa, as the graphics
cards have them) for the images of `ImagePersistenceExr`.

In memory, rows are ordered from the top one (y = 0) to the bottom one.
*/
class RGBAImageHDRUncompressed {
  private:
    int xSize;
    int ySize;
    /// OWN: array deleted in the destructor, and in `allocate` when it is replaced.
    RGBAPixelHDR *data;

  public:
    static const int COMPONENTS_PER_PIXEL = 4;

    RGBAImageHDRUncompressed();
    RGBAImageHDRUncompressed(const RGBAImageHDRUncompressed &) = delete;
    RGBAImageHDRUncompressed &operator=(const RGBAImageHDRUncompressed &) = delete;
    virtual ~RGBAImageHDRUncompressed();

    int getXSize() const { return xSize; }
    int getYSize() const { return ySize; }

    void allocate(int w, int h);

    /// BORROW: `pixelRef`: valid during the call; never deleted here.
    void getPixel(int x, int y, RGBAPixelHDR *pixelRef) const;
    void setPixel(int x, int y, const RGBAPixelHDR &pixel);

    /**
    The components themselves (no copy): `COMPONENTS_PER_PIXEL` numbers by
    pixel, red, green, blue and alpha, from the top row.
    */
    /// BORROW (return): storage of this object, or null before `allocate`; valid until `allocate`
    /// or its end; never deleted by the caller.
    unsigned short *getRawImageDirectBuffer();
    /// BORROW (return): storage of this object, or null before `allocate`; valid until `allocate`
    /// or its end; never deleted by the caller.
    const unsigned short *getRawImageDirectBuffer() const;
};

inline void RGBAImageHDRUncompressed::getPixel(int x, int y, RGBAPixelHDR *pixelRef) const {
    *pixelRef = data[y * xSize + x];
}

inline void RGBAImageHDRUncompressed::setPixel(int x, int y, const RGBAPixelHDR &pixel) {
    data[y * xSize + x] = pixel;
}

#endif
