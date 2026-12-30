#ifndef __IMAGE_PERSISTENCE_EXR__
#define __IMAGE_PERSISTENCE_EXR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/exr/_ExrHuffmanDecoder.h"
class RGBAImageHDRUncompressed;

/**
Reads the OpenEXR pictures (`.exr`). The components of the images are half precision floating point numbers (see
`HalfFloatMipmaps`), and an image without the channel `A` is opaque. The image has the pixels that the file has
(its data window), whatever their place in the picture (its display window).

This class itself reads the pictures of one part, in rows, with channels of 16 bits (`R`, `G`, `B` and perhaps
`A`), without compression or with the one that is called PIZ, a block of rows at a time. All the others need the
OpenEXR library (`isLibraryAvailable`): other compressions, tiles, several parts (the first one is read), channels
of 32 bits, which are rounded to 16, grays, or luminance and chroma.
*/
class ImagePersistenceExr {
  private:
    static const unsigned long MAGIC;
    // The version, and no marks for tiles, long names, deep data or several parts
    static const unsigned long VERSION;
    enum { HALF_KIND = 1 };
    enum { NO_COMPRESSION = 0 };
    enum { PIZ_COMPRESSION = 4 };
    enum { PIZ_ROWS = 32 };
    enum { LARGEST_SIDE = 8192 };
    enum { LARGEST_CHANNEL_COUNT = 16 };
    enum { NAME_LIMIT = 256 };
    static const long VALUE_COUNT;
    enum { ALPHA_PLACE = 3 };

    /// BORROW: data of the caller; must outlive this object; never deleted here.
    PersistenceElement &element;
    int width;
    int height;
    int compression;
    // The place of each channel of the file in a pixel, or -1 if it is not kept
    ArrayList<int> channels;
    _ExrHuffmanDecoder huffman;
    ArrayList<unsigned char> bytes;
    // The channels of a block, one after another
    ArrayList<unsigned short> values;

    explicit ImagePersistenceExr(PersistenceElement &element);
    ImagePersistenceExr(const ImagePersistenceExr &other);
    ImagePersistenceExr &operator=(const ImagePersistenceExr &other);

    /// Until a byte 0
    /// BORROW: `textRef`: valid during the call; never deleted here.
    BOOLEAN readName(String *textRef);
    BOOLEAN readChannels();
    BOOLEAN readWindow();
    BOOLEAN readHeader();
    BOOLEAN decodePiz(long byteCount, int rowCount);
    BOOLEAN readBlock(RGBAImageHDRUncompressed &image, int firstRow, int rowCount);
    /// OWN (return): new object, or null; the caller deletes it.
    RGBAImageHDRUncompressed *readImage();

  public:
    /// @return TRUE if Vitral was compiled with the OpenEXR library (the option `WITH_OPENEXR` of CMake)
    static BOOLEAN isLibraryAvailable();

    /// OWN (return): new object, or null if it is damaged or of another kind (reported to the `Logger`); the caller
    /// deletes it.
    /// @param element at the start of the picture; it has to be seekable
    /// @param name of the picture, for the message
    static RGBAImageHDRUncompressed *importRGBAHDR(PersistenceElement &element, const String &name);
    /// OWN (return): new object, or null if it is damaged or of another kind (reported to the `Logger`); the caller
    /// deletes it.
    static RGBAImageHDRUncompressed *importRGBAHDR(const File &file);
};

#endif
