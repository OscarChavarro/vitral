#include "vsdk/toolkit/io/image/exr/ImagePersistenceExr.h"

#include <limits.h>
#include "java/io/File.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/exr/_ExrLibraryReader.h"
#include "vsdk/toolkit/io/image/exr/_ExrWaveletDecoder.h"
#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"


const unsigned long ImagePersistenceExr::MAGIC = 0x01312f76UL;
const unsigned long ImagePersistenceExr::VERSION = 2UL;
const long ImagePersistenceExr::VALUE_COUNT = 65536L;

ImagePersistenceExr::ImagePersistenceExr(PersistenceElement &element):
    element(element),
    width(0),
    height(0),
    compression(-1)
{
}

BOOLEAN
ImagePersistenceExr::readName(String *textRef)
{
    char name[NAME_LIMIT];
    for ( int index = 0; index < NAME_LIMIT; index++ ) {
        int code = 0;
        if ( element.readUInt8(&code) != PERSISTENCE_OK ) {
            return FALSE;
        }
        name[index] = static_cast<char>(code);
        if ( code == 0 ) {
            *textRef = String(name);
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN
ImagePersistenceExr::readChannels()
{
    const char *const names[] = {"R", "G", "B", "A"};
    channels.clear();
    for ( int i = 0; i <= LARGEST_CHANNEL_COUNT; i++ ) {
        String name;
        long kind = 0;
        long horizontal = 0;
        long vertical = 0;
        if ( !readName(&name) ) {
            return FALSE;
        }
        if ( name.isEmpty() ) {
            return !channels.isEmpty();
        }
        // Between them, a mark for the programs that show it
        if ( element.readInt32LE(&kind) != PERSISTENCE_OK || element.skip(4) != PERSISTENCE_OK ||
            element.readInt32LE(&horizontal) != PERSISTENCE_OK || element.readInt32LE(&vertical) != PERSISTENCE_OK ||
            kind != HALF_KIND || horizontal != 1 || vertical != 1 ) {
            return FALSE;
        }
        int place = -1;
        for ( int j = 0; j < 4; j++ ) {
            place = name.equals(names[j]) ? j : place;
        }
        channels.add(place);
    }
    return FALSE;
}

BOOLEAN
ImagePersistenceExr::readWindow()
{
    long limits[4];
    for ( int index = 0; index < 4; index++ ) {
        long& limit = limits[index];
        if ( element.readInt32LE(&limit) != PERSISTENCE_OK || limit < -LARGEST_SIDE || limit > LARGEST_SIDE ) {
            return FALSE;
        }
    }
    width = limits[2] - limits[0] + 1;
    height = limits[3] - limits[1] + 1;
    return width > 0 && height > 0 && width <= LARGEST_SIDE && height <= LARGEST_SIDE;
}

BOOLEAN
ImagePersistenceExr::readHeader()
{
    unsigned long magic = 0;
    unsigned long version = 0;
    if ( element.readUInt32LE(&magic) != PERSISTENCE_OK || element.readUInt32LE(&version) != PERSISTENCE_OK ||
        magic != MAGIC || version != VERSION ) {
        return FALSE;
    }
    String name;
    if ( !readName(&name) ) {
        return FALSE;
    }
    while ( !name.isEmpty() ) {
        String kind;
        long size = 0;
        long start = 0;
        if ( !readName(&kind) || element.readInt32LE(&size) != PERSISTENCE_OK || size < 0 ||
            element.position(&start) != PERSISTENCE_OK || (name.equals("channels") && !readChannels()) ||
            (name.equals("dataWindow") && !readWindow()) ||
            (name.equals("compression") && element.readUInt8(&compression) != PERSISTENCE_OK) ||
            element.seek(start + size) != PERSISTENCE_OK || !readName(&name) ) {
            return FALSE;
        }
    }
    // Without them it is of grays, or of luminance and chroma
    const BOOLEAN colored = channels.contains(0) || channels.contains(1) || channels.contains(2);
    return width > 0 && colored &&
        (compression == NO_COMPRESSION || compression == PIZ_COMPRESSION);
}

/**
First, which numbers there are (a bit for each one); then the block of each channel with the places among them,
as averages and differences.
*/
BOOLEAN
ImagePersistenceExr::decodePiz(long byteCount, int rowCount)
{
    const unsigned char *const bytesRef = ArrayListStorage<unsigned char>::data(bytes);
    if ( byteCount < 4 ) {
        return FALSE;
    }
    const long first = bytesRef[0] | (long)bytesRef[1] << 8;
    const long last = bytesRef[2] | (long)bytesRef[3] << 8;
    long place = 4;
    ArrayList<unsigned short> numbers(VALUE_COUNT);
    numbers.add(0);
    for ( long mark = first; mark <= last; mark++ ) {
        if ( place >= byteCount || mark >= VALUE_COUNT / 8 ) {
            return FALSE;
        }
        const int marks = bytesRef[place++];
        for ( int j = 0; j < 8; j++ ) {
            if ( (marks & 1 << j) != 0 && (mark > 0 || j > 0) ) {
                numbers.add(static_cast<unsigned short>(8 * mark + j));
            }
        }
    }
    if ( place + 4 > byteCount ) {
        return FALSE;
    }
    const unsigned long size = static_cast<unsigned long>(bytesRef[place]) |
        static_cast<unsigned long>(bytesRef[place + 1]) << 8 | static_cast<unsigned long>(bytesRef[place + 2]) << 16 |
        static_cast<unsigned long>(bytesRef[place + 3]) << 24;
    place += 4;
    unsigned short *const valuesRef = ArrayListStorage<unsigned short>::data(values);
    const long channelSize = static_cast<long>(width) * rowCount;
    const long valueCount = channelSize * channels.size();
    if ( size > static_cast<unsigned long>(byteCount - place) ||
        !huffman.decode(bytesRef + place, static_cast<long>(size), valueCount, valuesRef) ) {
        return FALSE;
    }
    for ( long channel = 0; channel < channels.size(); channel++ ) {
        _ExrWaveletDecoder::decode(
            valuesRef + channel * channelSize, width, rowCount, static_cast<int>(numbers.size()) - 1);
    }
    for ( long i = 0; i < valueCount; i++ ) {
        valuesRef[i] = valuesRef[i] < numbers.size() ? numbers.get(valuesRef[i]) : 0;
    }
    return TRUE;
}

BOOLEAN
ImagePersistenceExr::readBlock(RGBAImageHDRUncompressed &image, int firstRow, int rowCount)
{
    long row = 0;
    long byteCount = 0;
    const long valueCount = static_cast<long>(width) * rowCount * channels.size();
    if ( element.readInt32LE(&row) != PERSISTENCE_OK || element.readInt32LE(&byteCount) != PERSISTENCE_OK ||
        byteCount < 0 || byteCount > 2 * valueCount ||
        byteCount > INT_MAX || element.readBytes(ArrayListStorage<unsigned char>::data(bytes), 0, (int)byteCount) != PERSISTENCE_OK ) {
        return FALSE;
    }
    // A block that does not get smaller is not compressed: then the channels are together in each row
    const BOOLEAN plain = byteCount == 2 * valueCount;
    if ( plain ) {
        for ( long i = 0; i < valueCount; i++ ) {
            values.set(i, static_cast<unsigned short>(bytes.get(2 * i) | bytes.get(2 * i + 1) << 8));
        }
    } else if ( compression != PIZ_COMPRESSION || !decodePiz(byteCount, rowCount) ) {
        return FALSE;
    }
    const unsigned short *const valuesRef = ArrayListStorage<unsigned short>::data(values);
    for ( int y = 0; y < rowCount; y++ ) {

        for ( long channel = 0; channel < channels.size(); channel++ ) {
            const int place = channels.get(channel);
            const unsigned short *const sourceRef =
                valuesRef + (plain ? y * channels.size() + channel : channel * rowCount + y) * width;
            for ( long x = 0; x < width && place >= 0; x++ ) {
                RGBAPixelHDR pixel;
                image.getPixel(x, firstRow + y, &pixel);
                if ( place == 0 ) pixel.setR(sourceRef[x]);
                else if ( place == 1 ) pixel.setG(sourceRef[x]);
                else if ( place == 2 ) pixel.setB(sourceRef[x]);
                else pixel.setA(sourceRef[x]);
                image.setPixel(x, firstRow + y, pixel);
            }
        }
    }
    return TRUE;
}

RGBAImageHDRUncompressed *
ImagePersistenceExr::readImage()
{
    if ( !readHeader() ) {
        return NULL;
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
        return NULL;
    }
    /// OWN: returned to the caller, or deleted here when a block is damaged.
    RGBAImageHDRUncompressed *image = new RGBAImageHDRUncompressed();
    image->allocate(width, height);
    if ( !channels.contains(ALPHA_PLACE) ) {
        const RGBAPixelHDR opaque(0, 0, 0, HalfFloatMipmaps::ONE);
        for ( long index = 0; index < static_cast<long>(width) * height; index++ ) {
            image->setPixel(index % width, index / width, opaque);
        }
    }
    for ( long row = 0; row < height; row += blockRows ) {
        const int rowCount = row + blockRows > height ? height - row : blockRows;
        if ( !readBlock(*image, row, rowCount) ) {
            delete image;
            return NULL;
        }
    }
    return image;
}

BOOLEAN
ImagePersistenceExr::isLibraryAvailable()
{
    return _ExrLibraryReader::isAvailable();
}

RGBAImageHDRUncompressed *
ImagePersistenceExr::importRGBAHDR(PersistenceElement &element, const String &name)
{
    long start = 0;
    String reason("The file can not be read twice");
    const BOOLEAN placed = element.position(&start) == PERSISTENCE_OK;
    ImagePersistenceExr reader(element);
    /// OWN: returned to the caller.
    RGBAImageHDRUncompressed *image = reader.readImage();
    if ( image == NULL && placed && element.seek(start) == PERSISTENCE_OK ) {
        image = _ExrLibraryReader::readImage(element, name, &reason);
    }
    if ( image == NULL ) {
        Logger::reportMessage("ImagePersistenceExr", Logger::ERROR, "importRGBAHDR",
            String("It is damaged, or it is not an OpenEXR picture of a known kind: ") + name + " (" + reason + ")");
    }
    return image;
}

RGBAImageHDRUncompressed *
ImagePersistenceExr::importRGBAHDR(const File &file)
{
    /// OWN: deleted here.
    PersistenceElement *element = FilePersistenceElement::open(file.getPath().c_str(), FilePersistenceElement::OPEN_READ);
    if ( element == NULL ) {
        Logger::reportMessage("ImagePersistenceExr", Logger::ERROR, "importRGBAHDR",
            String("Can not open ") + file.getPath());
        return NULL;
    }
    RGBAImageHDRUncompressed *image = importRGBAHDR(*element, file.getPath());
    delete element;
    return image;
}
