#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
RGBImageUncompressed::RGBImageUncompressed() :
    data(), xSize(0), ySize(0), rowStride(0) {
}

RGBImageUncompressed::~RGBImageUncompressed() {
}

void RGBImageUncompressed::detach() {
    data = java::ArrayList<char>();
}

int RGBImageUncompressed::getSizeInBytes() const {
    return xSize * ySize * 3 + 2 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void RGBImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    Image::setArrayAllocator(inArrayAllocatorRef);
    java::ArrayList<char> moved;
    getArrayAllocator()->allocateUint8Buffer(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

bool RGBImageUncompressed::init(int width, int height) {
    // As in Java, which cannot create an array of negative size
    if (width < 0 || height < 0) {
        data = java::ArrayList<char>();
        return false;
    }
    try {
        data = java::ArrayList<char>();
        getArrayAllocator()->allocateUint8Buffer(data, width * height * BYTES_PER_PIXEL);
        for (int i = 0; i < width * height * BYTES_PER_PIXEL; i++) {
            data.get(i) = 0;
        }
    } catch (...) {
        data = java::ArrayList<char>();
        return false;
    }
    xSize = width;
    ySize = height;
    rowStride = width * BYTES_PER_PIXEL;
    return true;
}

bool RGBImageUncompressed::initNoFill(int width, int height) {
    // As in Java, which cannot create an array of negative size
    if (width < 0 || height < 0) {
        data = java::ArrayList<char>();
        return false;
    }
    if (data.size() > 0 && width == xSize && height == ySize) {
        return true;
    }

    try {
        data = java::ArrayList<char>();
        getArrayAllocator()->allocateUint8Buffer(data, width * height * BYTES_PER_PIXEL);
    } catch (...) {
        data = java::ArrayList<char>();
        return false;
    }
    xSize = width;
    ySize = height;
    rowStride = width * BYTES_PER_PIXEL;
    return true;
}

int RGBImageUncompressed::pixelBaseIndex(int x, int y) const {
    return (ySize - 1 - y) * rowStride + x * BYTES_PER_PIXEL;
}

void RGBImageUncompressed::putPixel(int x, int y, char r, char g, char b) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = r;
    data.get(index + 1) = g;
    data.get(index + 2) = b;
}

void RGBImageUncompressed::putPixel(int x, int y, const RGBPixel* pRef) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = pRef->getR();
    data.get(index + 1) = pRef->getG();
    data.get(index + 2) = pRef->getB();
}

void RGBImageUncompressed::putPixelRgb(int x, int y, RGBPixel* pRef) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = pRef->getR();
    data.get(index + 1) = pRef->getG();
    data.get(index + 2) = pRef->getB();
}

RGBPixel* RGBImageUncompressed::getPixel(int x, int y) const {
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    int index = pixelBaseIndex(x, y);
    p->setR(data.get(index));
    p->setG(data.get(index + 1));
    p->setB(data.get(index + 2));
    return p;
}

RGBPixel* RGBImageUncompressed::getPixelRgb(int x, int y) const {
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    int index = pixelBaseIndex(x, y);
    p->setR(data.get(index));
    p->setG(data.get(index + 1));
    p->setB(data.get(index + 2));
    return p;
}

void RGBImageUncompressed::getPixelRgb(int x, int y, RGBPixel* pRef) const {
    int index = pixelBaseIndex(x, y);
    pRef->setR(data.get(index));
    pRef->setG(data.get(index + 1));
    pRef->setB(data.get(index + 2));
}

int RGBImageUncompressed::getXSize() const {
    return xSize;
}

int RGBImageUncompressed::getYSize() const {
    return ySize;
}

char* RGBImageUncompressed::getRawImage() const {
    if (data.size() == 0) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    char* copy = new char[xSize * ySize * BYTES_PER_PIXEL];
    for (int i = 0; i < xSize * ySize * BYTES_PER_PIXEL; i++) {
        copy[i] = data.get(i);
    }
    return copy;
}

int RGBImageUncompressed::getBytesPerPixel() const {
    return BYTES_PER_PIXEL;
}

char* RGBImageUncompressed::getRawImageDirectBuffer() {
    return ArrayListStorage::data(data);
}

const char* RGBImageUncompressed::getRawImageDirectBuffer() const {
    return ArrayListStorage::data(data);
}

void RGBImageUncompressed::setRawImage(int width, int height, char* imageDataRef) {
    xSize = width;
    ySize = height;
    rowStride = width * BYTES_PER_PIXEL;

    data = java::ArrayList<char>();
    if (imageDataRef != nullptr) {
        int size = width * height * BYTES_PER_PIXEL;
        getArrayAllocator()->allocateUint8Buffer(data, size);
        for (int i = 0; i < size; i++) {
            data.get(i) = imageDataRef[i];
        }
    } else {
        data = java::ArrayList<char>();
    }
}

RGBImageUncompressed* RGBImageUncompressed::clone() const {
    /// OWN: returned to the caller.
    RGBImageUncompressed* copy = new RGBImageUncompressed();
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            /// OWN: deleted in this function.
            RGBPixel* pixel = getPixel(x, y);
            copy->putPixel(x, y, pixel);
            delete pixel;
        }
    }
    return copy;
}

RGBAImageUncompressed* RGBImageUncompressed::cloneToRgba() const {
    /// OWN: returned to the caller.
    RGBAImageUncompressed* copy = new RGBAImageUncompressed();
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            /// OWN: deleted in this function.
            RGBPixel* source = getPixel(x, y);
            copy->putPixelA(x, y, source->getR(), source->getG(), source->getB(), (char)255);
            delete source;
        }
    }
    return copy;
}

void RGBImageUncompressed::dispose() {
    Entity::dispose();
}
