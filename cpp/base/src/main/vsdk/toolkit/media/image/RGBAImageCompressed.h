#ifndef __RGBA_IMAGE_COMPRESSED__
#define __RGBA_IMAGE_COMPRESSED__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBPixel;

/**
Compressed RGBA image storage. Pixel-level access is intentionally unsupported
because the contents remain in GPU-ready compressed blocks.
*/
class RGBAImageCompressed : public Image {

public:
    static const int COMPRESSION_UNKNOWN = 0;
    static const int COMPRESSION_DXT1 = 1;
    static const int COMPRESSION_DXT3 = 3;
    static const int COMPRESSION_DXT5 = 5;

private:
    /// OWN: array deleted in the destructor and in `detach`, and in the `init` methods when it is
    /// replaced.
    char* data;
    int xSize;
    int ySize;
    int compressionFormat;
    int compressedDataSize;

public:
    RGBAImageCompressed();
    RGBAImageCompressed(const RGBAImageCompressed &) = delete;
    RGBAImageCompressed &operator=(const RGBAImageCompressed &) = delete;
    virtual ~RGBAImageCompressed();

    void detach();

    virtual int getSizeInBytes() const override;

    virtual bool init(int width, int height) override;

    virtual bool initNoFill(int width, int height) override;

    /// BORROW: `compressedDataRef`: valid during the call; never deleted here.
    bool initCompressed(
        int width,
        int height,
        int compressionFormat,
        char* compressedDataRef,
        int dataSize);

    /// BORROW: `compressedDataRef`: valid during the call; never deleted here.
    void setRawImage(
        int width,
        int height,
        int compressionFormat,
        char* compressedDataRef,
        int dataSize);

    int getCompressionFormat() const;

    int getCompressedDataSize() const;

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;
    /// BORROW (return): array of this image; valid until it changes or ends; never deleted by the
    /// caller.
    virtual const char* getRawImageDirectBuffer() const override;
    /// BORROW (return): array of this image; valid until it changes or ends; never deleted by the
    /// caller.
    virtual char* getRawImageDirectBuffer() override;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef) override;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const override;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const override;

    virtual int getXSize() const override;

    virtual int getYSize() const override;

    /**
    Decodes the DXT1, DXT3 or DXT5 data (i.e. for renderers without S3TC
    texture support).
    @return r, g, b, a bytes of each pixel, row by row from the first row of
    the data (as uploaded to a texture), or an empty list (Java's null) if
    there is no data or the format is not one of them
    */
    java::ArrayList<unsigned char> decompressToRgba() const;

private:
    static int calculateTopLevelDataSize(int width, int height, int compressionFormat);
    /// BORROW: `dataRef`: valid during the call; never deleted here.
    static int readUShort(const unsigned char* dataRef, int offset);
    /// BORROW: `dataRef`: valid during the call; never deleted here.
    static int readInt(const unsigned char* dataRef, int offset);
    /// BORROW: `dataRef`: valid during the call; never deleted here.
    static unsigned long long readAlphaBits(const unsigned char* dataRef,
                                            int offset);
    /// BORROW: `rRef`, `gRef`, `bRef`: valid during the call; never deleted here.
    static void decodeRgb565(int packed, int rRef[4], int gRef[4], int bRef[4],
                             int index);
    /// BORROW: `outTableRef`: valid during the call; never deleted here.
    static void buildAlphaTable(int a0, int a1, int outTableRef[8]);
    /// BORROW: `methodRef`: valid during the call; never deleted here.
    void reportUnsupportedPixelAccess(const char* methodRef) const;
};

#endif
