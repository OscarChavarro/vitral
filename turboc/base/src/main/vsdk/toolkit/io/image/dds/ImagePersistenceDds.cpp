#include "vsdk/toolkit/io/image/dds/ImagePersistenceDds.h"

#include <string.h>
#include <limits.h>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"


ImagePersistenceDds::ImagePersistenceDds():
    element(NULL),
    format(UNKNOWN),
    width(0),
    height(0),
    levelCount(0),
    layerCount(0),
    level(0),
    layer(0),
    fileBytesPerPixel(0)
{
    for ( int i = 0; i < 4; i++ ) masks[i] = 0;
}

ImagePersistenceDds::~ImagePersistenceDds()
{
    delete element;
}

int
ImagePersistenceDds::findFormat(unsigned long code)
{
    const unsigned long kind = 0x545844UL;
    if ( (code & 0xffffffu) == kind ) {
        const unsigned long number = (code >> 24) - '0';
        if ( number == 1 ) {
            return BLOCKS_1;
        }
        if ( number == 2 || number == 3 ) {
            return BLOCKS_2;
        }
        return number == 4 || number == 5 ? (int)BLOCKS_3 : (int)UNKNOWN;
    }
    // The numbers of the formats of Direct3D 9
    const unsigned long fourHalves = 113;
    const unsigned long oneFloat = 114;
    if ( code == fourHalves ) {
        return HALF_FLOATS;
    }
    return code == oneFloat ? (int)FLOATS : (int)UNKNOWN;
}

BOOLEAN
ImagePersistenceDds::readHeader()
{
    const int wordCount = 32;
    const unsigned long headerSize = 124;
    const unsigned long signature = 0x20534444UL;
    const unsigned long withCode = 4;
    const unsigned long withAlpha = 1;
    const unsigned long cube = 0x200;
    unsigned long words[wordCount];
    for ( int i = 0; i < wordCount; i++ ) {
        if ( element->readUInt32LE(&words[i]) != PERSISTENCE_OK ) {
            return FALSE;
        }
    }
    if ( words[0] != signature || words[1] != headerSize || words[3] < 1 || words[4] < 1 ||
        words[3] > static_cast<unsigned long>(LARGEST_SIDE) || words[4] > static_cast<unsigned long>(LARGEST_SIDE) ||
        words[7] > static_cast<unsigned long>(LARGEST_LEVEL_COUNT) ) {
        return FALSE;
    }
    height = static_cast<int>(words[3]);
    width = static_cast<int>(words[4]);
    levelCount = words[7] < 1 ? 1 : static_cast<int>(words[7]);
    layerCount = (words[28] & cube) != 0 ? LAYER_COUNT_OF_CUBE : 1;
    if ( (words[20] & withCode) != 0 ) {
        format = findFormat(words[21]);
        return format != UNKNOWN;
    }
    const unsigned long bits = words[22];
    if ( bits != 8 && bits != 16 && bits != 24 && bits != 32 ) {
        return FALSE;
    }
    format = bits == 8 ? (int)GRAY : (int)COLORS;
    fileBytesPerPixel = static_cast<int>(bits / 8);
    for ( int channel = 0; channel < 4; channel++ ) {
        masks[channel] = channel < 3 || (words[20] & withAlpha) != 0 ? words[23 + channel] : 0;
    }
    return TRUE;
}

BOOLEAN
ImagePersistenceDds::open(PersistenceElement *newElement, const String &name)
{
    path = name;
    delete element;
    element = newElement;
    level = 0;
    layer = 0;
    if ( element == NULL ) {
        return FALSE;
    }
    if ( !readHeader() ) {
        Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "open",
            path + " is damaged, or it is of a kind that is not known");
        return FALSE;
    }
    return TRUE;
}

PersistenceElement *
ImagePersistenceDds::openFile(const File &file)
{
    PersistenceElement *opened = FilePersistenceElement::open(file.getPath().c_str(), FilePersistenceElement::OPEN_READ);
    if ( opened == NULL ) {
        Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "open", String("Can not open ") + file.getPath());
    }
    return opened;
}

BOOLEAN
ImagePersistenceDds::open(const File &file)
{
    return open(openFile(file), file.getPath());
}

int
ImagePersistenceDds::getFormat() const
{
    return format;
}

BOOLEAN
ImagePersistenceDds::isCompressed() const
{
    return format == BLOCKS_1 || format == BLOCKS_2 || format == BLOCKS_3;
}

int
ImagePersistenceDds::getWidth() const
{
    return width;
}

int
ImagePersistenceDds::getHeight() const
{
    return height;
}

int
ImagePersistenceDds::getLevelCount() const
{
    return levelCount;
}

int
ImagePersistenceDds::getLayerCount() const
{
    return layerCount;
}

unsigned char
ImagePersistenceDds::takeColor(unsigned long pixel, unsigned long mask, unsigned char otherwise)
{
    if ( mask == 0 ) {
        return otherwise;
    }
    unsigned long value = pixel & mask;
    unsigned long largest = mask;
    while ( (largest & 1) == 0 ) {
        largest >>= 1;
        value >>= 1;
    }
    return static_cast<unsigned char>((double)value * 255.0 / largest);
}

BOOLEAN
ImagePersistenceDds::readLevel(ArrayList<unsigned char> &bytes)
{
    bytes.clear();
    if ( element == NULL || layer >= layerCount ) {
        return FALSE;
    }
    const int levelWidth = (width >> level) > 1 ? width >> level : 1;
    const int levelHeight = (height >> level) > 1 ? height >> level : 1;
    long size = static_cast<long>(levelWidth) * levelHeight;
    if ( isCompressed() ) {
        size = ((levelWidth + 3L) / 4) * ((levelHeight + 3L) / 4) * (format == BLOCKS_1 ? 8 : 16);
    } else if ( format == HALF_FLOATS ) {
        size *= 8;
    } else if ( format != GRAY ) {
        size *= 4;
    }
    if ( size > 0x7fffffffL || size > (long)INT_MAX ) return FALSE;
    bytes.ensureCapacity(size);
    for ( long index = 0; index < size; index++ ) {
        bytes.add(0);
    }
    unsigned char *const bytesRef = ArrayListStorage<unsigned char>::data(bytes);
    // The plain colors are read at the end, and then they go to their places from the first one
    const long pixelCount = static_cast<long>(levelWidth) * levelHeight;
    const long fileSize = format == COLORS ? pixelCount * fileBytesPerPixel : size;
    const long start = size - fileSize;
    if ( element->readBytes(bytesRef, static_cast<int>(start), static_cast<int>(fileSize)) != PERSISTENCE_OK ) {
        bytes.clear();
        Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "readLevel", path + " is cut short");
        return FALSE;
    }
    for ( long i = 0; format == COLORS && i < pixelCount; i++ ) {
        unsigned long pixel = 0;
        for ( int j = 0; j < fileBytesPerPixel; j++ ) {
            pixel |= static_cast<unsigned long>(bytesRef[start + i * fileBytesPerPixel + j]) << (8 * j);
        }
        for ( int channel = 0; channel < 4; channel++ ) {
            bytesRef[4 * i + channel] = takeColor(pixel, masks[channel], channel == 3 ? 255 : 0);
        }
    }
    level++;
    if ( level == levelCount ) {
        level = 0;
        layer++;
    }
    return TRUE;
}

RGBAImageCompressed *
ImagePersistenceDds::readCompressedLevel()
{
    const int compressions[] = {RGBAImageCompressed::COMPRESSION_DXT1, RGBAImageCompressed::COMPRESSION_DXT3,
        RGBAImageCompressed::COMPRESSION_DXT5};
    const int levelWidth = MipmapSizes::computeSide(width, level);
    const int levelHeight = MipmapSizes::computeSide(height, level);
    ArrayList<unsigned char> bytes;
    if ( !readLevel(bytes) ) {
        return NULL;
    }
    /// OWN: returned to the caller, or deleted here.
    RGBAImageCompressed *image = new RGBAImageCompressed();
    if ( !image->initCompressed(levelWidth, levelHeight, compressions[format - BLOCKS_1],
             reinterpret_cast<char *>(ArrayListStorage<unsigned char>::data(bytes)), static_cast<int>(bytes.size())) ) {
        delete image;
        return NULL;
    }
    return image;
}

RGBAImageUncompressed *
ImagePersistenceDds::readColorLevel()
{
    const int levelWidth = MipmapSizes::computeSide(width, level);
    const int levelHeight = MipmapSizes::computeSide(height, level);
    ArrayList<unsigned char> bytes;
    if ( !readLevel(bytes) ) {
        return NULL;
    }
    /// OWN: returned to the caller.
    RGBAImageUncompressed *image = new RGBAImageUncompressed();
    image->init(levelWidth, levelHeight);
    char *const pixelsRef = image->getRawImageDirectBuffer();
    if ( format == COLORS ) {
        memcpy(pixelsRef, ArrayListStorage<unsigned char>::data(bytes), static_cast<size_t>(bytes.size()));
        return image;
    }
    for ( long i = 0; i < bytes.size(); i++ ) {
        for ( int j = 0; j < 3; j++ ) {
            pixelsRef[4 * i + j] = static_cast<char>(bytes.get(i));
        }
        pixelsRef[4 * i + 3] = static_cast<char>(255);
    }
    return image;
}

ArrayList<RGBAImageCompressed *>
ImagePersistenceDds::importLevels(PersistenceElement *newElement, const String &name)
{
    ArrayList<RGBAImageCompressed *> levels;
    ImagePersistenceDds reader;
    if ( !reader.open(newElement, name) ) {
        return levels;
    }
    if ( !reader.isCompressed() ) {
        Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "importLevels", name + " is not compressed");
        return levels;
    }
    for ( int i = 0; i < reader.levelCount; i++ ) {
        /// OWN: moved to the list, which goes to the caller.
        RGBAImageCompressed *image = reader.readCompressedLevel();
        if ( image == NULL ) {
            for ( long j = 0; j < levels.size(); j++ ) {
                delete levels.get(j);
            }
            levels.clear();
            return levels;
        }
        levels.add(image);
    }
    return levels;
}

ArrayList<RGBAImageCompressed *>
ImagePersistenceDds::importLevels(const File &file)
{
    /// OWN: deleted by the other `importLevels`.
    PersistenceElement *opened = openFile(file);
    return opened == NULL ? ArrayList<RGBAImageCompressed *>() : importLevels(opened, file.getPath());
}

Image *
ImagePersistenceDds::importImage(const File &file)
{
    ImagePersistenceDds reader;
    if ( !reader.open(file) ) {
        return NULL;
    }
    if ( reader.isCompressed() ) {
        return reader.readCompressedLevel();
    }
    if ( reader.format == COLORS || reader.format == GRAY ) {
        return reader.readColorLevel();
    }
    Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "importImage", file.getPath() + " is of floats");
    return NULL;
}

RGBAImageUncompressed *
ImagePersistenceDds::importRGBA(const File &file)
{
    Image *image = importImage(file);
    if ( image == NULL || !RGBAImageCompressed::CLASS.isAssignableFrom(image->getClass()) ) {
        return static_cast<RGBAImageUncompressed *>(image);
    }
    const RGBAImageCompressed *compressedRef = static_cast<RGBAImageCompressed *>(image);
    RGBAImageUncompressed *decompressed = ImageOperations::decompress(*compressedRef);
    delete image;
    return decompressed;
}
