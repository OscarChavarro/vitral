#include <stdio.h>
#include <string.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

ImagePersistenceTarga::ImagePersistenceTarga() :
    idLength(0), colorMapType(0), imageType(0), cMapStart(0), cMapLength(0),
    cMapDepth(0), xOffset(0), yOffset(0), xSize(0), ySize(0), pixelDepth(0),
    imageDescriptor(0)
{
}

BOOLEAN
ImagePersistenceTarga::rgbFormatSupported(const String& fileExtension) const
{
    return fileExtension.equals("tga");
}

BOOLEAN
ImagePersistenceTarga::rgbaFormatSupported(const String& fileExtension) const
{
    return fileExtension.equals("tga");
}

/// BORROW: string constant; never deleted.
static const char* const IO_ERROR = "I/O Error while reading the image";

int
ImagePersistenceTarga::shortLE(const unsigned char* headerRef, int offset)
{
    return headerRef[offset] | (headerRef[offset + 1] << 8);
}

/**
@return null if the data are a targa image this class reads, and otherwise
why they are not (an `ImageNotRecognizedException` in Java)
*/
const char*
ImagePersistenceTarga::read(PersistenceElement& element, char* messageRef,
                            int messageSize)
{
    unsigned char header[HEADER_SIZE];
    if ( element.readBytes(header, 0, HEADER_SIZE) != PERSISTENCE_OK ) {
        return IO_ERROR;
    }
    idLength = header[0];
    colorMapType = header[1];
    imageType = header[2];
    cMapStart = shortLE(header, 3);
    cMapLength = shortLE(header, 5);
    cMapDepth = header[7];
    xOffset = shortLE(header, 8);
    yOffset = shortLE(header, 10);
    xSize = shortLE(header, 12);
    ySize = shortLE(header, 14);
    pixelDepth = header[16];
    imageDescriptor = header[17];

    const BOOLEAN gray = imageType == TYPE_GRAY_SCALE || imageType == TYPE_RLE_GRAY_SCALE;
    switch ( imageType ) {
      case TYPE_TRUE_COLOR:
      case TYPE_RLE_TRUE_COLOR:
      case TYPE_GRAY_SCALE:
      case TYPE_RLE_GRAY_SCALE:
        break;
      case TYPE_COLOR_MAPPED:
      case TYPE_RLE_COLOR_MAPPED:
        return "Cannot load images with color map";
      default:
        snprintf(messageRef, messageSize,
                      "Image type not recognized: %d", imageType);
        return messageRef;
    }
    if ( gray ? pixelDepth != 8 && pixelDepth != 16 : pixelDepth != 24 && pixelDepth != 32 ) {
        snprintf(messageRef, messageSize,
                      "Cannot load images of %d bits by pixel", pixelDepth);
        return messageRef;
    }
    const long largestSize = 0x7fffffffL;
    // In floating point: the product does not fit in the `long` of some platforms
    if ( static_cast<double>(xSize) * ySize * bytesPerPixel() > static_cast<double>(largestSize) ) {
        return "The image is too large";
    }

    // The identification text and the color map are skipped, reading them: to
    // jump beyond the end of a file is not an error
    const int colorMapBytes = colorMapType == 0 ? 0 :
        cMapLength * ((cMapDepth + 7) / 8);
    unsigned char ignored[256];
    for ( int left = idLength + colorMapBytes; left > 0; ) {
        const int count = left < static_cast<int>(sizeof(ignored)) ? left : static_cast<int>(sizeof(ignored));
        if ( element.readBytes(ignored, 0, count) != PERSISTENCE_OK ) {
            return IO_ERROR;
        }
        left -= count;
    }

    const int size = xSize * ySize * bytesPerPixel();
    pixels = Collections<unsigned char>::nCopies(size, 0);
    if ( size == 0 ) {
        return NULL;
    }
    const BOOLEAN correct = imageType == TYPE_TRUE_COLOR || imageType == TYPE_GRAY_SCALE ?
        element.readBytes(ArrayListStorage<unsigned char>::data(pixels), 0, size) == PERSISTENCE_OK : readRunLength(element);
    if ( !correct ) {
        return IO_ERROR;
    }
    orderComponents();
    return NULL;
}

int
ImagePersistenceTarga::bytesPerPixel() const
{
    return pixelDepth / 8;
}

void
ImagePersistenceTarga::orderComponents()
{
    const int length = bytesPerPixel();
    if ( length < 3 ) {
        return;
    }
    /// BORROW: storage of `pixels`; never deleted here.
    unsigned char* pixelRef = ArrayListStorage<unsigned char>::data(pixels);
    for ( long left = pixels.size(); left > 0; left -= length ) {
        const unsigned char blue = pixelRef[0];
        pixelRef[0] = pixelRef[2];
        pixelRef[2] = blue;
        pixelRef += length;
    }
}

/**
Reads packets of up to 128 pixels, given by a header byte with the count
minus one, followed by a pixel that is repeated or by its pixels. What the
last packet has beyond the end of the image is not used.
*/
BOOLEAN
ImagePersistenceTarga::readRunLength(PersistenceElement& element)
{
    const int length = bytesPerPixel();
    /// BORROW: storage of `pixels`; never deleted here.
    unsigned char* targetRef = ArrayListStorage<unsigned char>::data(pixels);
    int left = xSize * ySize;
    while ( left > 0 ) {
        // The header, and the first pixel, which both kinds of packets have
        unsigned char start[5];
        if ( element.readBytes(start, 0, 1 + length) != PERSISTENCE_OK ) {
            return FALSE;
        }
        const int packetLength = (start[0] & ~REPEATED_PACKET) + 1;
        const int count = packetLength < left ? packetLength : left;
        memcpy(targetRef, start + 1, static_cast<size_t>(length));
        if ( (start[0] & REPEATED_PACKET) != 0 ) {
            for ( int i = length; i < count * length; i++ ) {
                targetRef[i] = targetRef[i - length];
            }
        }
        else if ( count > 1 &&
                  element.readBytes(targetRef, length, (count - 1) * length) != PERSISTENCE_OK ) {
            return FALSE;
        }
        targetRef += count * length;
        left -= count;
    }
    return TRUE;
}

int
ImagePersistenceTarga::getPixelDepth() const
{
    return pixelDepth;
}

void
ImagePersistenceTarga::printInfo() const
{
    printf("idLength: %d\n", idLength);
    printf("colorMapType: %d\n", colorMapType);
    printf("imageType: %d\n", imageType);
    printf("cMapStart: %d\n", cMapStart);
    printf("cMapLength: %d\n", cMapLength);
    printf("cMapDepth: %d\n", cMapDepth);
    printf("xOffset: %d\n", xOffset);
    printf("yOffset: %d\n", yOffset);
    printf("xSize: %d\n", xSize);
    printf("ySize: %d\n", ySize);
    printf("pixelDepth: %d\n", pixelDepth);
    printf("imageDescriptor: %d\n", imageDescriptor);
}

int
ImagePersistenceTarga::getYSize() const
{
    return ySize;
}

int
ImagePersistenceTarga::getXSize() const
{
    return xSize;
}

const ArrayList<unsigned char>&
ImagePersistenceTarga::getTexture() const
{
    return pixels;
}

BOOLEAN
ImagePersistenceTarga::readOrReport(PersistenceElement& element, const String& name)
{
    char message[64];
    /// BORROW: result of `ImagePersistenceTarga::read`, string constant or `message`; valid in this
    /// function; never deleted here.
    const char* problemRef;
    try {
        problemRef = read(element, message, static_cast<int>(sizeof(message)));
    }
    catch ( const IOException& ) {
        problemRef = IO_ERROR;
    }
    if ( problemRef != NULL ) {
        Logger::reportMessage("ImagePersistenceTarga", Logger::ERROR,
            "readOrReport", String(problemRef) + ": " + name);
        return FALSE;
    }
    return TRUE;
}

BOOLEAN
ImagePersistenceTarga::openOrReport(const File& inFileFd)
{
    /// OWN: deleted in this function.
    PersistenceElement* element = inFileFd.isDirectory() ? NULL :
        FilePersistenceElement::open(inFileFd.getPath().c_str(), OPEN_READ);
    if ( element == NULL ) {
        Logger::reportMessage("ImagePersistenceTarga", Logger::ERROR,
            "openOrReport", String(IO_ERROR) + ": " + inFileFd.getPath());
        return FALSE;
    }
    const BOOLEAN correct = readOrReport(*element, inFileFd.getPath());
    delete element;
    return correct;
}

void
ImagePersistenceTarga::copyRows(Image& image) const
{
    const long rowSize = static_cast<long>(xSize) * bytesPerPixel();
    /// BORROW: array of the image; never deleted here.
    char* const targetRef = image.getRawImageDirectBuffer();
    if ( targetRef == NULL || rowSize == 0 ) {
        return;
    }
    const unsigned char* const sourceRef = ArrayListStorage<unsigned char>::data(pixels);
    const BOOLEAN fromTop = (imageDescriptor & TOP_ORIGIN) != 0;
    if ( fromTop == image.isRawImageFromTop() ) {
        memcpy(targetRef, sourceRef, static_cast<size_t>(rowSize * ySize));
        return;
    }
    for ( long row = 0; row < ySize; row++ ) {
        memcpy(targetRef + (ySize - 1 - row) * rowSize, sourceRef + row * rowSize,
                    static_cast<size_t>(rowSize));
    }
}

Image*
ImagePersistenceTarga::createImage() const
{
    /// OWN: returned to the caller.
    Image* img = ImageOperations::createImage(bytesPerPixel(), xSize, ySize);
    copyRows(*img);
    return img;
}

RGBImageUncompressed*
ImagePersistenceTarga::createRGB() const
{
    /// OWN: returned to the caller.
    RGBImageUncompressed* img = new RGBImageUncompressed();
    img->init(xSize, ySize);
    const int length = bytesPerPixel();
    if ( length == 3 ) {
        copyRows(*img);
        return img;
    }
    const BOOLEAN fromTop = (imageDescriptor & TOP_ORIGIN) != 0;
    /// BORROW: storage of `pixels`; never deleted here.
    const unsigned char* pixelRef = ArrayListStorage<unsigned char>::data(pixels);
    for ( int row = 0; row < ySize; row++ ) {
        const int y = fromTop ? row : ySize - 1 - row;
        for ( int x = 0; x < xSize; x++ ) {
            const int green = length < 3 ? 0 : 1;
            const int blue = length < 3 ? 0 : 2;
            img->putPixel(x, y, static_cast<char>(pixelRef[0]), static_cast<char>(pixelRef[green]),
                          static_cast<char>(pixelRef[blue]));
            pixelRef += length;
        }
    }
    return img;
}

RGBAImageUncompressed*
ImagePersistenceTarga::createRGBA() const
{
    /// OWN: returned to the caller.
    RGBAImageUncompressed* img = new RGBAImageUncompressed();
    img->init(xSize, ySize);
    const int length = bytesPerPixel();
    if ( length == 4 ) {
        copyRows(*img);
        return img;
    }
    const BOOLEAN fromTop = (imageDescriptor & TOP_ORIGIN) != 0;
    /// BORROW: storage of `pixels`; never deleted here.
    const unsigned char* pixelRef = ArrayListStorage<unsigned char>::data(pixels);
    for ( int row = 0; row < ySize; row++ ) {
        const int y = fromTop ? row : ySize - 1 - row;
        for ( int x = 0; x < xSize; x++ ) {
            const int green = length < 3 ? 0 : 1;
            const int blue = length < 3 ? 0 : 2;
            const char alpha = length == 2 ? static_cast<char>(pixelRef[1]) : static_cast<char>(255);
            img->putPixel(x, y, static_cast<char>(pixelRef[0]), static_cast<char>(pixelRef[green]),
                          static_cast<char>(pixelRef[blue]), alpha);
            pixelRef += length;
        }
    }
    return img;
}

RGBImageUncompressed*
ImagePersistenceTarga::importRGB(const File& inFileFd)
{
    return openOrReport(inFileFd) ? createRGB() : NULL;
}

RGBImageUncompressed*
ImagePersistenceTarga::importRGB(PersistenceElement& element, const String& name)
{
    return readOrReport(element, name) ? createRGB() : NULL;
}

RGBAImageUncompressed*
ImagePersistenceTarga::importRGBA(const File& inFileFd)
{
    return openOrReport(inFileFd) ? createRGBA() : NULL;
}

RGBAImageUncompressed*
ImagePersistenceTarga::importRGBA(PersistenceElement& element, const String& name)
{
    return readOrReport(element, name) ? createRGBA() : NULL;
}

Image*
ImagePersistenceTarga::importImage(const File& inFileFd)
{
    return openOrReport(inFileFd) ? createImage() : NULL;
}

Image*
ImagePersistenceTarga::importImage(PersistenceElement& element, const String& name)
{
    return readOrReport(element, name) ? createImage() : NULL;
}
