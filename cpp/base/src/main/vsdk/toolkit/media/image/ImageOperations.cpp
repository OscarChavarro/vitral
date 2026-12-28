#include "vsdk/toolkit/media/image/ImageOperations.h"

#include <cstring>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/media/image/GrayAlphaImageUncompressed.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/palette/GrayScalePalette.h"

Image *
ImageOperations::createImage(int bytesPerPixel, int width, int height)
{
    /// OWN: returned to the caller.
    Image *image = nullptr;
    switch ( bytesPerPixel ) {
      case 1:
        image = new IndexedColorImageUncompressed(new GrayScalePalette());
        break;
      case 2:
        image = new GrayAlphaImageUncompressed();
        break;
      case 3:
        image = new RGBImageUncompressed();
        break;
      case 4:
        image = new RGBAImageUncompressed();
        break;
      default:
        return nullptr;
    }
    image->init(width, height);
    return image;
}

void
ImageOperations::reverseRows(Image &image)
{
    /// BORROW: array of the image; never deleted here.
    char *const pixelsRef = image.getRawImageDirectBuffer();
    const int height = image.getYSize();
    const size_t rowSize = static_cast<size_t>(image.getXSize()) * static_cast<size_t>(image.getBytesPerPixel());
    if ( pixelsRef == nullptr || rowSize == 0 ) {
        return;
    }
    /// OWN: deleted here.
    char *row = new char[rowSize];
    for ( int y = 0; y < height / 2; y++ ) {
        char *lowerRef = pixelsRef + rowSize * static_cast<size_t>(y);
        char *upperRef = pixelsRef + rowSize * static_cast<size_t>(height - 1 - y);
        std::memcpy(row, lowerRef, rowSize);
        std::memcpy(lowerRef, upperRef, rowSize);
        std::memcpy(upperRef, row, rowSize);
    }
    delete[] row;
}

Image *
ImageOperations::createReversed(const Image &image)
{
    const int width = image.getXSize();
    const int height = image.getYSize();
    /// BORROW: array of the image; never deleted here.
    const char *const sourceRef = image.getRawImageDirectBuffer();
    /// OWN: returned to the caller.
    Image *result = sourceRef == nullptr ? nullptr : createImage(image.getBytesPerPixel(), width, height);
    if ( result == nullptr ) {
        return nullptr;
    }
    const size_t rowSize = static_cast<size_t>(width) * static_cast<size_t>(image.getBytesPerPixel());
    /// BORROW: array of the new image; never deleted here.
    char *const targetRef = result->getRawImageDirectBuffer();
    for ( int y = 0; y < height; y++ ) {
        std::memcpy(targetRef + rowSize * static_cast<size_t>(height - 1 - y),
            sourceRef + rowSize * static_cast<size_t>(y), rowSize);
    }
    return result;
}

RGBAImageUncompressed *
ImageOperations::flipVertically(const RGBAImageUncompressed &image)
{
    return static_cast<RGBAImageUncompressed *>(createReversed(image));
}

RGBAImageUncompressed *
ImageOperations::flipHorizontally(const RGBAImageUncompressed &image)
{
    const int width = image.getXSize();
    const int height = image.getYSize();
    const size_t rowSize = static_cast<size_t>(width) * CHANNEL_COUNT;
    /// OWN: returned to the caller.
    RGBAImageUncompressed *result = new RGBAImageUncompressed();
    result->init(width, height);
    const char *const sourceRef = image.getRawImageDirectBuffer();
    char *const targetRef = result->getRawImageDirectBuffer();
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            std::memcpy(targetRef + rowSize * static_cast<size_t>(y) + static_cast<size_t>(width - 1 - x) * CHANNEL_COUNT,
                sourceRef + rowSize * static_cast<size_t>(y) + static_cast<size_t>(x) * CHANNEL_COUNT, CHANNEL_COUNT);
        }
    }
    return result;
}

void
ImageOperations::halvePixels(const unsigned char *sourceRef, int width, int height, int bytesPerPixel,
                             Rounding rounding, unsigned char *targetRef)
{
    const long rowSize = static_cast<long>(width) * bytesPerPixel;
    const int nextWidth = width > 1 ? width / 2 : 1;
    const int nextHeight = height > 1 ? height / 2 : 1;
    const long sideStep = width > 1 ? bytesPerPixel : 0;
    const long rowStep = height > 1 ? rowSize : 0;
    const int extra = rounding == Rounding::NEAREST ? 2 : 0;
    for ( int y = 0; y < nextHeight; y++ ) {
        const unsigned char *pixelRef = sourceRef + 2 * y * rowSize;
        for ( int x = 0; x < nextWidth; x++ ) {
            for ( int i = 0; i < bytesPerPixel; i++ ) {
                const int sum = pixelRef[0] + pixelRef[sideStep] + pixelRef[rowStep] + pixelRef[rowStep + sideStep];
                *targetRef++ = static_cast<unsigned char>((sum + extra) / 4);
                pixelRef++;
            }
            pixelRef += sideStep;
        }
    }
}

Image *
ImageOperations::halve(const Image &image, Rounding rounding)
{
    const int width = image.getXSize();
    const int height = image.getYSize();
    /// BORROW: array of the image; never deleted here.
    const char *const sourceRef = image.getRawImageDirectBuffer();
    /// OWN: returned to the caller.
    Image *result = sourceRef == nullptr ? nullptr :
        createImage(image.getBytesPerPixel(), width > 1 ? width / 2 : 1, height > 1 ? height / 2 : 1);
    if ( result != nullptr ) {
        halvePixels(reinterpret_cast<const unsigned char *>(sourceRef), width, height, image.getBytesPerPixel(),
            rounding, reinterpret_cast<unsigned char *>(result->getRawImageDirectBuffer()));
    }
    return result;
}

RGBAImageUncompressed *
ImageOperations::halve(const RGBAImageUncompressed &image)
{
    return static_cast<RGBAImageUncompressed *>(halve(image, Rounding::DOWN));
}

RGBAImageUncompressed *
ImageOperations::decompress(const RGBAImageCompressed &image)
{
    const java::ArrayList<unsigned char> pixels = image.decompressToRgba();
    /// OWN: returned to the caller.
    RGBAImageUncompressed *result = new RGBAImageUncompressed();
    if ( pixels.size() > 0 ) {
        result->init(image.getXSize(), image.getYSize());
        std::memcpy(result->getRawImageDirectBuffer(), ArrayListStorage::data(pixels),
            static_cast<size_t>(pixels.size()));
    }
    return result;
}
