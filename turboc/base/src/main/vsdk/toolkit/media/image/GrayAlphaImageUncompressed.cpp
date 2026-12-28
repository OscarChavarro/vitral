#include <string.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/media/image/GrayAlphaImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

GrayAlphaImageUncompressed::GrayAlphaImageUncompressed() :
    data(), xSize(0), ySize(0) {
}

GrayAlphaImageUncompressed::~GrayAlphaImageUncompressed() {
}

int GrayAlphaImageUncompressed::getSizeInBytes() const {
    return xSize * ySize * BYTES_PER_PIXEL + 2 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void GrayAlphaImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    Image::setArrayAllocator(inArrayAllocatorRef);
    ArrayList<char> moved;
    getArrayAllocator()->allocateUint8Buffer(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

/// The arrays of the allocators come filled with zeros
BOOLEAN GrayAlphaImageUncompressed::init(int width, int height) {
    data = ArrayList<char>();
    return initNoFill(width, height);
}

BOOLEAN GrayAlphaImageUncompressed::initNoFill(int width, int height) {
    // As in Java, which cannot create an array of negative size
    if (width < 0 || height < 0) {
        data = ArrayList<char>();
        return FALSE;
    }
    if (data.size() > 0 && width == xSize && height == ySize) {
        return TRUE;
    }
    try {
        data = ArrayList<char>();
        getArrayAllocator()->allocateUint8Buffer(data, static_cast<long int>(width) * height * BYTES_PER_PIXEL);
    } catch (...) {
        data = ArrayList<char>();
        return FALSE;
    }
    xSize = width;
    ySize = height;
    return TRUE;
}

int GrayAlphaImageUncompressed::pixelBaseIndex(int x, int y) const {
    return ((ySize - 1 - y) * xSize + x) * BYTES_PER_PIXEL;
}

void GrayAlphaImageUncompressed::putPixel(int x, int y, char gray, char alpha) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = gray;
    data.get(index + 1) = alpha;
}

void GrayAlphaImageUncompressed::putPixelRgb(int x, int y, RGBPixel* pRef) {
    int sum = static_cast<unsigned char>(pRef->getR()) + static_cast<unsigned char>(pRef->getG()) +
        static_cast<unsigned char>(pRef->getB());
    putPixel(x, y, static_cast<char>(sum / 3), static_cast<char>(255));
}

char GrayAlphaImageUncompressed::getGray(int x, int y) const {
    return data.get(pixelBaseIndex(x, y));
}

char GrayAlphaImageUncompressed::getAlpha(int x, int y) const {
    return data.get(pixelBaseIndex(x, y) + 1);
}

RGBPixel* GrayAlphaImageUncompressed::getPixelRgb(int x, int y) const {
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    getPixelRgb(x, y, p);
    return p;
}

void GrayAlphaImageUncompressed::getPixelRgb(int x, int y, RGBPixel* pRef) const {
    char gray = getGray(x, y);
    pRef->setR(gray);
    pRef->setG(gray);
    pRef->setB(gray);
}

int GrayAlphaImageUncompressed::getXSize() const {
    return xSize;
}

int GrayAlphaImageUncompressed::getYSize() const {
    return ySize;
}

int GrayAlphaImageUncompressed::getBytesPerPixel() const {
    return BYTES_PER_PIXEL;
}

char* GrayAlphaImageUncompressed::getRawImage() const {
    if (data.size() == 0) {
        return NULL;
    }
    /// OWN: returned to the caller.
    char* copy = new char[data.size()];
    memcpy(copy, ArrayListStorage<char>::data(data), static_cast<size_t>(data.size()));
    return copy;
}

char* GrayAlphaImageUncompressed::getRawImageDirectBuffer() {
    return ArrayListStorage<char>::data(data);
}

const char* GrayAlphaImageUncompressed::getRawImageDirectBuffer() const {
    return ArrayListStorage<char>::data(data);
}

void GrayAlphaImageUncompressed::setRawImage(int width, int height, const char* imageDataRef) {
    if (imageDataRef == NULL) {
        data = ArrayList<char>();
        xSize = width;
        ySize = height;
    }
    else if (initNoFill(width, height) && data.size() > 0) {
        memcpy(ArrayListStorage<char>::data(data), imageDataRef, static_cast<size_t>(data.size()));
    }
}

const Class GrayAlphaImageUncompressed::CLASS = { "GrayAlphaImageUncompressed", &Image::CLASS };

const Class* GrayAlphaImageUncompressed::getClass() const
{
    return &CLASS;
}
