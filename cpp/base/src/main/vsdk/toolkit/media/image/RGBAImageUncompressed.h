#ifndef __RGBA_IMAGE_UNCOMPRESSED__
#define __RGBA_IMAGE_UNCOMPRESSED__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBAPixel;

/**
Current class is a specific low level implementation of an uncompressed
32 bits per pixel RGBA image over a byte array.

Pixel coordinates have their origin on the upper left corner: `getPixel(x, 0)`
is on the top row. In memory, rows are ordered from the bottom one to the top
one, and from left to right on each row, which is the order OpenGL expects:
`getRawImage` and `setRawImage` use that order.
*/
class RGBAImageUncompressed : public Image {

private:
    static const int BYTES_PER_PIXEL = 4;

    java::ArrayList<char> data;
    int xSize;
    int ySize;

    int pixelBaseIndex(int x, int y) const;

public:
    RGBAImageUncompressed();
    virtual ~RGBAImageUncompressed();

    void detach();

    virtual int getSizeInBytes() const override;
    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image; never
    /// deleted here.
    virtual void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef) override;

    virtual bool init(int width, int height) override;

    virtual bool initNoFill(int width, int height) override;

    void putPixel(int x, int y, char r, char g, char b, char a);
    void putPixelA(int x, int y, char r, char g, char b, char a);
    /// BORROW: `pRef`: valid during the call; never deleted here.
    void putPixel(int x, int y, const RGBAPixel* pRef);

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef) override;

    /// OWN (return): new object; the caller deletes it.
    RGBAPixel* getPixel(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const override;

    /// OWN (return): new object; the caller deletes it.
    RGBAPixel* getPixelRgba(int x, int y) const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const override;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    void getPixelRgba(int x, int y, RGBAPixel* pRef) const;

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
    RGBAImageUncompressed* clone() const;

    virtual void dispose() override;
};

#endif
