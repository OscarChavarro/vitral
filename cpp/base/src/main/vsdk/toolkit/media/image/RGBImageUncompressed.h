#ifndef __RGB_IMAGE_UNCOMPRESSED__
#define __RGB_IMAGE_UNCOMPRESSED__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBPixel;
class RGBAImageUncompressed;

/**
Current class is a specific low level implementation of an uncompressed
24 bits per pixel RGB image over a byte array.

Pixel coordinates have their origin on the upper left corner. In memory, as in
`RGBAImageUncompressed`, rows are ordered from the bottom one to the top one,
and from left to right on each row: `getRawImage`, `getRawImageDirectBuffer`
and `setRawImage` use that order.
*/
class RGBImageUncompressed : public Image {

private:
    static const int BYTES_PER_PIXEL = 3;

    java::ArrayList<char> data;
    int xSize;
    int ySize;
    int rowStride;

    int pixelBaseIndex(int x, int y) const;

public:
    RGBImageUncompressed();
    virtual ~RGBImageUncompressed();

    void detach();

    virtual int getSizeInBytes() const override;
    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image; never
    /// deleted here.
    virtual void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef) override;

    virtual bool init(int width, int height) override;

    virtual bool initNoFill(int width, int height) override;

    void putPixel(int x, int y, char r, char g, char b);
    /// BORROW: `pRef`: valid during the call; never deleted here.
    void putPixel(int x, int y, const RGBPixel* pRef);

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef) override;

    /// OWN (return): new object; the caller deletes it.
    RGBPixel* getPixel(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const override;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const override;

    virtual int getXSize() const override;

    virtual int getYSize() const override;

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;

    virtual int getBytesPerPixel() const override;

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
    RGBImageUncompressed* clone() const;

    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* cloneToRgba() const;

    virtual void dispose() override;
};

#endif
