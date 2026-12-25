#ifndef __RGBA_IMAGE_HDR_UNCOMPRESSED__
#define __RGBA_IMAGE_HDR_UNCOMPRESSED__

#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"
class RGBAImageHDRUncompressed {
  private:
    int xSize;
    int ySize;
    /// OWN: array deleted in the destructor, and in `allocate` when it is replaced.
    RGBAPixelHDR *data;

  public:
    RGBAImageHDRUncompressed();
    virtual ~RGBAImageHDRUncompressed();

    int getXSize() const { return xSize; }
    int getYSize() const { return ySize; }

    void allocate(int w, int h);

    /// BORROW: `pixelRef`: valid during the call; never deleted here.
    void getPixel(int x, int y, RGBAPixelHDR *pixelRef) const;
    void setPixel(int x, int y, const RGBAPixelHDR &pixel);
private:
    // Not copyable: declared and not defined
    RGBAImageHDRUncompressed(const RGBAImageHDRUncompressed&);
    RGBAImageHDRUncompressed& operator=(const RGBAImageHDRUncompressed&);
};

inline void RGBAImageHDRUncompressed::getPixel(int x, int y, RGBAPixelHDR *pixelRef) const {
    *pixelRef = data[y * xSize + x];
}

inline void RGBAImageHDRUncompressed::setPixel(int x, int y, const RGBAPixelHDR &pixel) {
    data[y * xSize + x] = pixel;
}

#endif
