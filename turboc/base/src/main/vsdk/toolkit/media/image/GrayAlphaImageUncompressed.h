#ifndef __GRAY_ALPHA_IMAGE__
#define __GRAY_ALPHA_IMAGE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBPixel;

/**
Current class is a specific low level implementation of an uncompressed
16 bits per pixel image over a byte array: a gray level and its transparency.
It also holds any other image of two channels of 8 bits by pixel.

Pixel coordinates have their origin on the upper left corner. In memory, as in
`RGBAImageUncompressed`, rows are ordered from the bottom one to the top one,
and from left to right on each row: `getRawImage`, `getRawImageDirectBuffer`
and `setRawImage` use that order.
*/
class GrayAlphaImageUncompressed : public Image {

private:
    enum { BYTES_PER_PIXEL = 2 };

    ArrayList<char> data;
    int xSize;
    int ySize;

    int pixelBaseIndex(int x, int y) const;

public:
    static const Class CLASS;
    virtual const Class* getClass() const;
    GrayAlphaImageUncompressed();
    virtual ~GrayAlphaImageUncompressed();

    virtual int getSizeInBytes() const;
    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image; never
    /// deleted here.
    virtual void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);

    virtual BOOLEAN init(int width, int height);

    virtual BOOLEAN initNoFill(int width, int height);

    void putPixel(int x, int y, char gray, char alpha);

    /// The gray is the average of the three components, and the pixel is opaque
    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef);

    char getGray(int x, int y) const;
    char getAlpha(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const;

    virtual int getXSize() const;

    virtual int getYSize() const;

    virtual int getBytesPerPixel() const;

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;

    // The pixels themselves (no copy), in the order of `getRawImage`: to read
    // or modify the image without copying it. Null if not initialized.
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends;
    /// never deleted by the caller.
    virtual char* getRawImageDirectBuffer();
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends;
    /// never deleted by the caller.
    virtual const char* getRawImageDirectBuffer() const;

    /// BORROW: `dataRef`: valid during the call; never deleted here.
    void setRawImage(int xSize, int ySize, const char* dataRef);
};

#endif
