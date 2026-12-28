#include "vsdk/toolkit/io/image/exr/ImagePersistenceExr.h"

#include "java/io/File.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/exr/_ExrLibraryReader.h"
#include "vsdk/toolkit/io/image/exr/_ExrWaveletDecoder.h"
#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

const int ImagePersistenceExr::ALPHA_PLACE;

ImagePersistenceExr::ImagePersistenceExr(PersistenceElement &element):
    element(element),
    width(0),
    height(0),
    compression(-1)
{
}

bool
ImagePersistenceExr::readName(java::String *textRef)
{
    char name[NAME_LIMIT] = {};
    for ( char &letter : name ) {
        int code = 0;
        if ( element.readUInt8(&code) != PERSISTENCE_OK ) {
            return false;
        }
        letter = static_cast<char>(code);
        if ( code == 0 ) {
            *textRef = java::String(name);
            return true;
        }
    }
    return false;
}

bool
ImagePersistenceExr::readChannels()
{
    const char *const names[] = {"R", "G", "B", "A"};
    channels.clear();
    for ( int i = 0; i <= LARGEST_CHANNEL_COUNT; i++ ) {
        java::String name;
        int kind = 0;
        int horizontal = 0;
        int vertical = 0;
        if ( !readName(&name) ) {
            return false;
        }
        if ( name.isEmpty() ) {
            return !channels.isEmpty();
        }
        // Between them, a mark for the programs that show it
        if ( element.readInt32LE(&kind) != PERSISTENCE_OK || element.skip(4) != PERSISTENCE_OK ||
            element.readInt32LE(&horizontal) != PERSISTENCE_OK || element.readInt32LE(&vertical) != PERSISTENCE_OK ||
            kind != HALF_KIND || horizontal != 1 || vertical != 1 ) {
            return false;
        }
        int place = -1;
        for ( int j = 0; j < RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL; j++ ) {
            place = name.equals(names[j]) ? j : place;
        }
        channels.add(place);
    }
    return false;
}

bool
ImagePersistenceExr::readWindow()
{
    int limits[4] = {};
    for ( int &limit : limits ) {
        if ( element.readInt32LE(&limit) != PERSISTENCE_OK || limit < -LARGEST_SIDE || limit > LARGEST_SIDE ) {
            return false;
        }
    }
    width = limits[2] - limits[0] + 1;
    height = limits[3] - limits[1] + 1;
    return width > 0 && height > 0 && width <= LARGEST_SIDE && height <= LARGEST_SIDE;
}

bool
ImagePersistenceExr::readHeader()
{
    unsigned int magic = 0;
    unsigned int version = 0;
    if ( element.readUInt32LE(&magic) != PERSISTENCE_OK || element.readUInt32LE(&version) != PERSISTENCE_OK ||
        magic != MAGIC || version != VERSION ) {
        return false;
    }
    java::String name;
    if ( !readName(&name) ) {
        return false;
    }
    while ( !name.isEmpty() ) {
        java::String kind;
        int size = 0;
        long start = 0;
        if ( !readName(&kind) || element.readInt32LE(&size) != PERSISTENCE_OK || size < 0 ||
            element.position(&start) != PERSISTENCE_OK || (name.equals("channels") && !readChannels()) ||
            (name.equals("dataWindow") && !readWindow()) ||
            (name.equals("compression") && element.readUInt8(&compression) != PERSISTENCE_OK) ||
            element.seek(start + size) != PERSISTENCE_OK || !readName(&name) ) {
            return false;
        }
    }
    // Without them it is of grays, or of luminance and chroma
    const bool colored = channels.contains(0) || channels.contains(1) || channels.contains(2);
    return width > 0 && colored &&
        (compression == NO_COMPRESSION || compression == PIZ_COMPRESSION);
}

/**
First, which numbers there are (a bit for each one); then the block of each channel with the places among them,
as averages and differences.
*/
bool
ImagePersistenceExr::decodePiz(long byteCount, int rowCount)
{
    const unsigned char *const bytesRef = ArrayListStorage::data(bytes);
    if ( byteCount < 4 ) {
        return false;
    }
    const int first = bytesRef[0] | bytesRef[1] << 8;
    const int last = bytesRef[2] | bytesRef[3] << 8;
    long place = 4;
    java::ArrayList<unsigned short> numbers(VALUE_COUNT);
    numbers.add(0);
    for ( int i = first; i <= last; i++ ) {
        if ( place >= byteCount || i >= VALUE_COUNT / 8 ) {
            return false;
        }
        const int marks = bytesRef[place++];
        for ( int j = 0; j < 8; j++ ) {
            if ( (marks & 1 << j) != 0 && (i > 0 || j > 0) ) {
                numbers.add(static_cast<unsigned short>(8 * i + j));
            }
        }
    }
    if ( place + 4 > byteCount ) {
        return false;
    }
    const unsigned int size = static_cast<unsigned int>(bytesRef[place]) |
        static_cast<unsigned int>(bytesRef[place + 1]) << 8 | static_cast<unsigned int>(bytesRef[place + 2]) << 16 |
        static_cast<unsigned int>(bytesRef[place + 3]) << 24;
    place += 4;
    unsigned short *const valuesRef = ArrayListStorage::data(values);
    const long channelSize = static_cast<long>(width) * rowCount;
    const long valueCount = channelSize * channels.size();
    if ( size > static_cast<unsigned long>(byteCount - place) ||
        !huffman.decode(bytesRef + place, static_cast<long>(size), valueCount, valuesRef) ) {
        return false;
    }
    for ( long i = 0; i < channels.size(); i++ ) {
        _ExrWaveletDecoder::decode(
            valuesRef + i * channelSize, width, rowCount, static_cast<int>(numbers.size()) - 1);
    }
    for ( long i = 0; i < valueCount; i++ ) {
        valuesRef[i] = valuesRef[i] < numbers.size() ? numbers.get(valuesRef[i]) : 0;
    }
    return true;
}

bool
ImagePersistenceExr::readBlock(RGBAImageHDRUncompressed &image, int firstRow, int rowCount)
{
    int row = 0;
    int byteCount = 0;
    const long valueCount = static_cast<long>(width) * rowCount * channels.size();
    if ( element.readInt32LE(&row) != PERSISTENCE_OK || element.readInt32LE(&byteCount) != PERSISTENCE_OK ||
        byteCount < 0 || byteCount > 2 * valueCount ||
        element.readBytes(ArrayListStorage::data(bytes), 0, byteCount) != PERSISTENCE_OK ) {
        return false;
    }
    // A block that does not get smaller is not compressed: then the channels are together in each row
    const bool plain = byteCount == 2 * valueCount;
    if ( plain ) {
        for ( long i = 0; i < valueCount; i++ ) {
            values.set(i, static_cast<unsigned short>(bytes.get(2 * i) | bytes.get(2 * i + 1) << 8));
        }
    } else if ( compression != PIZ_COMPRESSION || !decodePiz(byteCount, rowCount) ) {
        return false;
    }
    const unsigned short *const valuesRef = ArrayListStorage::data(values);
    for ( int y = 0; y < rowCount; y++ ) {
        unsigned short *const rowRef =
            image.getRawImageDirectBuffer() + static_cast<long>(firstRow + y) * width * RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL;
        for ( long channel = 0; channel < channels.size(); channel++ ) {
            const int place = channels.get(channel);
            const unsigned short *const sourceRef =
                valuesRef + (plain ? y * channels.size() + channel : channel * rowCount + y) * width;
            for ( long x = 0; x < width && place >= 0; x++ ) {
                rowRef[x * RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL + place] = sourceRef[x];
            }
        }
    }
    return true;
}

RGBAImageHDRUncompressed *
ImagePersistenceExr::readImage()
{
    if ( !readHeader() ) {
        return nullptr;
    }
    const int blockRows = compression == PIZ_COMPRESSION ? PIZ_ROWS : 1;
    const int blockCount = (height + blockRows - 1) / blockRows;
    const long valueCount = static_cast<long>(width) * blockRows * channels.size();
    bytes.ensureCapacity(2 * valueCount);
    values.ensureCapacity(valueCount);
    for ( long i = 0; i < valueCount; i++ ) {
        bytes.add(0);
        bytes.add(0);
        values.add(0);
    }
    // The place of each block: they are read in their order
    if ( element.skip(8L * blockCount) != PERSISTENCE_OK ) {
        return nullptr;
    }
    /// OWN: returned to the caller, or deleted here when a block is damaged.
    RGBAImageHDRUncompressed *image = new RGBAImageHDRUncompressed();
    image->allocate(width, height);
    if ( !channels.contains(ALPHA_PLACE) ) {
        unsigned short *const pixelsRef = image->getRawImageDirectBuffer();
        for ( long i = 0; i < static_cast<long>(width) * height; i++ ) {
            pixelsRef[i * RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL + ALPHA_PLACE] = HalfFloatMipmaps::ONE;
        }
    }
    for ( int row = 0; row < height; row += blockRows ) {
        const int rowCount = row + blockRows > height ? height - row : blockRows;
        if ( !readBlock(*image, row, rowCount) ) {
            delete image;
            return nullptr;
        }
    }
    return image;
}

bool
ImagePersistenceExr::isLibraryAvailable()
{
    return _ExrLibraryReader::isAvailable();
}

RGBAImageHDRUncompressed *
ImagePersistenceExr::importRGBAHDR(PersistenceElement &element, const java::String &name)
{
    long start = 0;
    java::String reason("The file can not be read twice");
    const bool placed = element.position(&start) == PERSISTENCE_OK;
    ImagePersistenceExr reader(element);
    /// OWN: returned to the caller.
    RGBAImageHDRUncompressed *image = reader.readImage();
    if ( image == nullptr && placed && element.seek(start) == PERSISTENCE_OK ) {
        image = _ExrLibraryReader::readImage(element, name, &reason);
    }
    if ( image == nullptr ) {
        Logger::reportMessage("ImagePersistenceExr", Logger::ERROR, "importRGBAHDR",
            java::String("It is damaged, or it is not an OpenEXR picture of a known kind: ") + name + " (" + reason + ")");
    }
    return image;
}

RGBAImageHDRUncompressed *
ImagePersistenceExr::importRGBAHDR(const java::File &file)
{
    /// OWN: deleted here.
    PersistenceElement *element = FilePersistenceElement::open(file.getPath().c_str(), FilePersistenceElement::OPEN_READ);
    if ( element == nullptr ) {
        Logger::reportMessage("ImagePersistenceExr", Logger::ERROR, "importRGBAHDR",
            java::String("Can not open ") + file.getPath());
        return nullptr;
    }
    RGBAImageHDRUncompressed *image = importRGBAHDR(*element, file.getPath());
    delete element;
    return image;
}
