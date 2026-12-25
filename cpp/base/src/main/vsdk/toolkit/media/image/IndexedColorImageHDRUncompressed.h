#ifndef __INDEXED_COLOR_IMAGE_HDR_UNCOMPRESSED__
#define __INDEXED_COLOR_IMAGE_HDR_UNCOMPRESSED__

#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"
class IndexedColorImageHDRUncompressed {
  private:
    /// OWN: array deleted in the destructor, and in `allocate` when it is replaced.
    unsigned char *data;
    int xSize;
    int ySize;
    int colorMapSize;
    /// OWN: array deleted in the destructor and when `setColorTable` replaces it.
    RGBAPixelHDR *colorTable;

  public:
    IndexedColorImageHDRUncompressed();
    IndexedColorImageHDRUncompressed(const IndexedColorImageHDRUncompressed &) = delete;
    IndexedColorImageHDRUncompressed &operator=(const IndexedColorImageHDRUncompressed &) = delete;
    virtual ~IndexedColorImageHDRUncompressed();

    int getXSize() const;
    int getYSize() const;
    void setXSize(int w);
    void setYSize(int h);

    int getColorMapSize() const;
    void setColorMapSize(int n);
    /// BORROW (return): table owned by this image; valid until `setColorTable` or its end; never
    /// deleted by the caller.
    RGBAPixelHDR *getColorTable() const;
    /// OWN: `ct`: array whose ownership passes to this image; deleted in the destructor; the
    /// previous one is not deleted.
    void setColorTable(RGBAPixelHDR *ct);

    void allocate(int w, int h);

    unsigned char getPixel(int x, int y) const;
    void setPixel(int x, int y, unsigned char value);
};

inline unsigned char IndexedColorImageHDRUncompressed::getPixel(int x, int y) const {
    return data[y * xSize + x];
}

inline void IndexedColorImageHDRUncompressed::setPixel(int x, int y, unsigned char value) {
    data[y * xSize + x] = value;
}

#endif
