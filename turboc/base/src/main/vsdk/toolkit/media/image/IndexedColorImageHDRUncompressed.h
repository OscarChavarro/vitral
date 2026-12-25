#ifndef __INDXD_CLR_IMG_HDR_UNCMPRSSD__
#define __INDXD_CLR_IMG_HDR_UNCMPRSSD__

#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"
class IndexedColorImageHDRUncompressed {
  private:
    /// OWN: array deleted in the destructor, and in `allocate` when it is replaced.
    unsigned char *data;
    int xSize;
    int ySize;
    int colorMapSize;
    /// OWN: array deleted in `setColorTable` and in the destructor.
    RGBAPixelHDR *colorTable;

  public:
    IndexedColorImageHDRUncompressed();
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
    /// OWN: `ct`: array whose ownership passes to this image, which deletes the previous
    /// one; deleted in the destructor.
    void setColorTable(RGBAPixelHDR *ct);

    void allocate(int w, int h);

    unsigned char getPixel(int x, int y) const;
    void setPixel(int x, int y, unsigned char value);
private:
    // Not copyable: declared and not defined
    IndexedColorImageHDRUncompressed(const IndexedColorImageHDRUncompressed&);
    IndexedColorImageHDRUncompressed& operator=(const IndexedColorImageHDRUncompressed&);
};

inline unsigned char IndexedColorImageHDRUncompressed::getPixel(int x, int y) const {
    return data[y * xSize + x];
}

inline void IndexedColorImageHDRUncompressed::setPixel(int x, int y, unsigned char value) {
    data[y * xSize + x] = value;
}

#endif
