#ifndef __IMAGE_PERSISTENCE_DDS__
#define __IMAGE_PERSISTENCE_DDS__

#include "java/io/File.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
class Image;
class RGBAImageCompressed;
class RGBAImageUncompressed;

/**
Reads the pictures of `.dds` files level by level, from the largest one to the smallest one, so that only one of them is
in memory: compressed in blocks, of plain colors, of half floats, or of floats. The rows are in the order of the file.
*/
class ImagePersistenceDds {
  public:
    // The kinds of pixels that it gives
    /// Red, green, blue and alpha, a byte each, whatever the order in the file
    static const int COLORS = 0;
    static const int GRAY = 1;
    /// DXT1, DXT3 and DXT5
    static const int BLOCKS_1 = 2;
    static const int BLOCKS_2 = 3;
    static const int BLOCKS_3 = 4;
    /// Four half floats
    static const int HALF_FLOATS = 5;
    static const int FLOATS = 6;

  private:
    static const int UNKNOWN = -1;
    static const int LARGEST_SIDE = 16384;
    static const int LARGEST_LEVEL_COUNT = 15;
    static const int LAYER_COUNT_OF_CUBE = 6;

    /// OWN: deleted in the destructor.
    PersistenceElement *element;
    java::String path;
    int format;
    int width;
    int height;
    int levelCount;
    int layerCount;
    int level;
    int layer;
    // Only for the plain colors
    int fileBytesPerPixel;
    unsigned int masks[4];

    ImagePersistenceDds(const ImagePersistenceDds &other);
    ImagePersistenceDds &operator=(const ImagePersistenceDds &other);

    /// OWN (return): new object, or null if it can not be opened (reported to the `Logger`); the caller deletes it.
    static PersistenceElement *openFile(const java::File &file);
    static int findFormat(unsigned int code);
    bool readHeader();
    /// OWN (return): new object, or null if it can not be read; the caller deletes it.
    RGBAImageCompressed *readCompressedLevel();
    /// OWN (return): new object, or null if it can not be read; the caller deletes it.
    RGBAImageUncompressed *readColorLevel();
    static unsigned char takeColor(unsigned int pixel, unsigned int mask, unsigned char otherwise);

  public:
    ImagePersistenceDds();
    ~ImagePersistenceDds();

    /// @return false if it can not be read (reported to the `Logger`)
    bool open(const java::File &file);
    /// The same, from any source of bytes
    /// OWN: `newElement`: deleted in the destructor, or when another one is opened, also when this gives false.
    /// @param name of the picture, for the messages
    bool open(PersistenceElement *newElement, const java::String &name);

    int getFormat() const;
    bool isCompressed() const;
    int getWidth() const;
    int getHeight() const;
    int getLevelCount() const;
    /// 6 for a cube, or 1
    int getLayerCount() const;

    /**
    The next level: all the ones of the first side of a cube go before the ones of the second.
    @return false if there are no more, or the file is cut short (then it is reported to the `Logger`)
    */
    bool readLevel(java::ArrayList<unsigned char> &bytes);

    /**
    A picture compressed with DXT1, DXT3 or DXT5 and all the smaller versions that its file has, so that a texture
    gets them compressed.
    @return from the largest version to the smallest one; none if it is not such a picture or it is cut short
    (reported to the `Logger`)
    */
    /// OWN: `newElement`: deleted here.
    /// OWN (return): new elements; the caller deletes them.
    static java::ArrayList<RGBAImageCompressed *> importLevels(PersistenceElement *newElement, const java::String &name);
    static java::ArrayList<RGBAImageCompressed *> importLevels(const java::File &file);

    /**
    The picture without its smaller versions, or the first side of a cube, as it is in the file.
    @return a `RGBAImageCompressed`, or a `RGBAImageUncompressed` if the file has plain colors or grays; null if it
    has floats or it can not be read (reported to the `Logger`)
    */
    /// OWN (return): new object, or null; the caller deletes it.
    static Image *importImage(const java::File &file);

    /**
    The same picture, decompressed here if it was compressed. The first row of the file is at the start of the memory,
    so a texture made of it has the same coordinates as one made of the picture of `importImage`.
    */
    /// OWN (return): new object, or null; the caller deletes it.
    static RGBAImageUncompressed *importRGBA(const java::File &file);
};

#endif
