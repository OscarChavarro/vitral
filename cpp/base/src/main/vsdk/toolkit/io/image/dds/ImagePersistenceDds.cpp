#include "vsdk/toolkit/io/image/dds/ImagePersistenceDds.h"

#include <cstring>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

const int ImagePersistenceDds::COLORS;
const int ImagePersistenceDds::GRAY;
const int ImagePersistenceDds::BLOCKS_1;
const int ImagePersistenceDds::BLOCKS_2;
const int ImagePersistenceDds::BLOCKS_3;
const int ImagePersistenceDds::HALF_FLOATS;
const int ImagePersistenceDds::FLOATS;

ImagePersistenceDds::ImagePersistenceDds():
    element(nullptr),
    format(UNKNOWN),
    width(0),
    height(0),
    levelCount(0),
    layerCount(0),
    level(0),
    layer(0),
    fileBytesPerPixel(0),
    masks{0u, 0u, 0u, 0u}
{
}

ImagePersistenceDds::~ImagePersistenceDds()
{
    delete element;
}

int
ImagePersistenceDds::findFormat(unsigned int code)
{
    const unsigned int kind = 'D' | 'X' << 8 | 'T' << 16;
    if ( (code & 0xffffffu) == kind ) {
        const unsigned int number = (code >> 24) - '0';
        if ( number == 1 ) {
            return BLOCKS_1;
        }
        if ( number == 2 || number == 3 ) {
            return BLOCKS_2;
        }
        return number == 4 || number == 5 ? BLOCKS_3 : UNKNOWN;
    }
    // The numbers of the formats of Direct3D 9
    const unsigned int fourHalves = 113;
    const unsigned int oneFloat = 114;
    if ( code == fourHalves ) {
        return HALF_FLOATS;
    }
    return code == oneFloat ? FLOATS : UNKNOWN;
}

bool
ImagePersistenceDds::readHeader()
{
    const int wordCount = 32;
    const unsigned int headerSize = 124;
    const unsigned int signature = 'D' | 'D' << 8 | 'S' << 16 | static_cast<unsigned int>(' ') << 24;
    const unsigned int withCode = 4;
    const unsigned int withAlpha = 1;
    const unsigned int cube = 0x200;
    unsigned int words[wordCount];
    for ( int i = 0; i < wordCount; i++ ) {
        if ( element->readUInt32LE(&words[i]) != PERSISTENCE_OK ) {
            return false;
        }
    }
    if ( words[0] != signature || words[1] != headerSize || words[3] < 1 || words[4] < 1 ||
        words[3] > static_cast<unsigned int>(LARGEST_SIDE) || words[4] > static_cast<unsigned int>(LARGEST_SIDE) ||
        words[7] > static_cast<unsigned int>(LARGEST_LEVEL_COUNT) ) {
        return false;
    }
    height = static_cast<int>(words[3]);
    width = static_cast<int>(words[4]);
    levelCount = words[7] < 1 ? 1 : static_cast<int>(words[7]);
    layerCount = (words[28] & cube) != 0 ? LAYER_COUNT_OF_CUBE : 1;
    if ( (words[20] & withCode) != 0 ) {
        format = findFormat(words[21]);
        return format != UNKNOWN;
    }
    const unsigned int bits = words[22];
    if ( bits != 8 && bits != 16 && bits != 24 && bits != 32 ) {
        return false;
    }
    format = bits == 8 ? GRAY : COLORS;
    fileBytesPerPixel = static_cast<int>(bits / 8);
    for ( int i = 0; i < 4; i++ ) {
        masks[i] = i < 3 || (words[20] & withAlpha) != 0 ? words[23 + i] : 0;
    }
    return true;
}

bool
ImagePersistenceDds::open(PersistenceElement *newElement, const java::String &name)
{
    path = name;
    delete element;
    element = newElement;
    level = 0;
    layer = 0;
    if ( element == nullptr ) {
        return false;
    }
    if ( !readHeader() ) {
        Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "open",
            path + " is damaged, or it is of a kind that is not known");
        return false;
    }
    return true;
}

PersistenceElement *
ImagePersistenceDds::openFile(const java::File &file)
{
    PersistenceElement *opened = FilePersistenceElement::open(file.getPath().c_str(), FilePersistenceElement::OPEN_READ);
    if ( opened == nullptr ) {
        Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "open", java::String("Can not open ") + file.getPath());
    }
    return opened;
}

bool
ImagePersistenceDds::open(const java::File &file)
{
    return open(openFile(file), file.getPath());
}

int
ImagePersistenceDds::getFormat() const
{
    return format;
}

bool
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
ImagePersistenceDds::takeColor(unsigned int pixel, unsigned int mask, unsigned char otherwise)
{
    if ( mask == 0 ) {
        return otherwise;
    }
    unsigned int value = pixel & mask;
    unsigned int largest = mask;
    while ( (largest & 1) == 0 ) {
        largest >>= 1;
        value >>= 1;
    }
    return static_cast<unsigned char>(value * 255ull / largest);
}

bool
ImagePersistenceDds::readLevel(java::ArrayList<unsigned char> &bytes)
{
    bytes.clear();
    if ( element == nullptr || layer >= layerCount ) {
        return false;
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
    bytes.ensureCapacity(size);
    for ( long i = 0; i < size; i++ ) {
        bytes.add(0);
    }
    unsigned char *const bytesRef = ArrayListStorage::data(bytes);
    // The plain colors are read at the end, and then they go to their places from the first one
    const long pixelCount = static_cast<long>(levelWidth) * levelHeight;
    const long fileSize = format == COLORS ? pixelCount * fileBytesPerPixel : size;
    const long start = size - fileSize;
    if ( element->readBytes(bytesRef, static_cast<int>(start), static_cast<int>(fileSize)) != PERSISTENCE_OK ) {
        bytes.clear();
        Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "readLevel", path + " is cut short");
        return false;
    }
    for ( long i = 0; format == COLORS && i < pixelCount; i++ ) {
        unsigned int pixel = 0;
        for ( int j = 0; j < fileBytesPerPixel; j++ ) {
            pixel |= static_cast<unsigned int>(bytesRef[start + i * fileBytesPerPixel + j]) << (8 * j);
        }
        for ( int j = 0; j < 4; j++ ) {
            bytesRef[4 * i + j] = takeColor(pixel, masks[j], j == 3 ? 255 : 0);
        }
    }
    level++;
    if ( level == levelCount ) {
        level = 0;
        layer++;
    }
    return true;
}

RGBAImageCompressed *
ImagePersistenceDds::readCompressedLevel()
{
    const int compressions[] = {RGBAImageCompressed::COMPRESSION_DXT1, RGBAImageCompressed::COMPRESSION_DXT3,
        RGBAImageCompressed::COMPRESSION_DXT5};
    const int levelWidth = MipmapSizes::computeSide(width, level);
    const int levelHeight = MipmapSizes::computeSide(height, level);
    java::ArrayList<unsigned char> bytes;
    if ( !readLevel(bytes) ) {
        return nullptr;
    }
    /// OWN: returned to the caller, or deleted here.
    RGBAImageCompressed *image = new RGBAImageCompressed();
    if ( !image->initCompressed(levelWidth, levelHeight, compressions[format - BLOCKS_1],
             reinterpret_cast<char *>(ArrayListStorage::data(bytes)), static_cast<int>(bytes.size())) ) {
        delete image;
        return nullptr;
    }
    return image;
}

RGBAImageUncompressed *
ImagePersistenceDds::readColorLevel()
{
    const int levelWidth = MipmapSizes::computeSide(width, level);
    const int levelHeight = MipmapSizes::computeSide(height, level);
    java::ArrayList<unsigned char> bytes;
    if ( !readLevel(bytes) ) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    RGBAImageUncompressed *image = new RGBAImageUncompressed();
    image->init(levelWidth, levelHeight);
    char *const pixelsRef = image->getRawImageDirectBuffer();
    if ( format == COLORS ) {
        std::memcpy(pixelsRef, ArrayListStorage::data(bytes), static_cast<size_t>(bytes.size()));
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

java::ArrayList<RGBAImageCompressed *>
ImagePersistenceDds::importLevels(PersistenceElement *newElement, const java::String &name)
{
    java::ArrayList<RGBAImageCompressed *> levels;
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
        if ( image == nullptr ) {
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

java::ArrayList<RGBAImageCompressed *>
ImagePersistenceDds::importLevels(const java::File &file)
{
    /// OWN: deleted by the other `importLevels`.
    PersistenceElement *opened = openFile(file);
    return opened == nullptr ? java::ArrayList<RGBAImageCompressed *>() : importLevels(opened, file.getPath());
}

Image *
ImagePersistenceDds::importImage(const java::File &file)
{
    ImagePersistenceDds reader;
    if ( !reader.open(file) ) {
        return nullptr;
    }
    if ( reader.isCompressed() ) {
        return reader.readCompressedLevel();
    }
    if ( reader.format == COLORS || reader.format == GRAY ) {
        return reader.readColorLevel();
    }
    Logger::reportMessage("ImagePersistenceDds", Logger::ERROR, "importImage", file.getPath() + " is of floats");
    return nullptr;
}

RGBAImageUncompressed *
ImagePersistenceDds::importRGBA(const java::File &file)
{
    Image *image = importImage(file);
    const RGBAImageCompressed *compressedRef = dynamic_cast<const RGBAImageCompressed *>(image);
    if ( compressedRef == nullptr ) {
        return dynamic_cast<RGBAImageUncompressed *>(image);
    }
    RGBAImageUncompressed *decompressed = ImageOperations::decompress(*compressedRef);
    delete image;
    return decompressed;
}
