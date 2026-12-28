#ifndef __INDEXED_COLOR_IMAGE_UNCOMPRESSED__
#define __INDEXED_COLOR_IMAGE_UNCOMPRESSED__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBColorPalette;
class RGBAImageUncompressed;
class RGBPixel;
class ColorRgb;

/**
This class represents an indexed color image, where each pixel is stored as
an index into a color palette.
*/
class IndexedColorImageUncompressed : public Image {

private:
    java::ArrayList<char> data;
    int xSize;
    int ySize;
    /// OWN: deleted in the destructor and when `setColorTable` replaces it.
    RGBColorPalette* colorTable;

    int pixelBaseIndex(int x, int y) const;

public:
    /// OWN: `colorTable`: ownership passes to this image; deleted in the destructor; null for a new
    /// gray palette.
    IndexedColorImageUncompressed(RGBColorPalette* colorTable = nullptr);
    IndexedColorImageUncompressed(const IndexedColorImageUncompressed &) = delete;
    IndexedColorImageUncompressed &operator=(const IndexedColorImageUncompressed &) = delete;
    virtual ~IndexedColorImageUncompressed();

    virtual int getSizeInBytes() const override;
    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image; never
    /// deleted here.
    virtual void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef) override;

    virtual bool init(int width, int height) override;

    virtual bool initNoFill(int width, int height) override;

    void putPixel(int x, int y, char colorIndex);

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef) override;

    char getPixel(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const override;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const override;

    virtual int getXSize() const override;

    virtual int getYSize() const override;

    /// BORROW (return): table owned by this image; valid until `setColorTable` or its end; never
    /// deleted by the caller.
    RGBColorPalette* getColorTable() const;
    /// OWN: `colorTable`: ownership passes to this image; deleted in the destructor; the previous
    /// one is not deleted.
    void setColorTable(RGBColorPalette* colorTable);

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;

    virtual int getBytesPerPixel() const override;

    /// @return true: the first row in memory is the top one
    virtual bool isRawImageFromTop() const override;

    // The pixels themselves (no copy), in the order of `getRawImage`: to read
    // or modify the image without copying it. Null if not initialized.
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends;
    /// never deleted by the caller.
    virtual char* getRawImageDirectBuffer() override;
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends;
    /// never deleted by the caller.
    virtual const char* getRawImageDirectBuffer() const override;

    /// BORROW: `dataRef`: valid during the call; never deleted here.
    void setRawImage(int xSize, int ySize, char* dataRef);

    /// OWN (return): new object; the caller deletes it.
    IndexedColorImageUncompressed* clone() const;

    /**
    @return a gray level, translucent (alpha 128) copy of this image, owned
    by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* exportToRgbaImage() const;
};

#endif
