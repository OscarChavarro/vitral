#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
RGBAImageUncompressed::RGBAImageUncompressed() :
    data(), xSize(0), ySize(0) {
}

RGBAImageUncompressed::~RGBAImageUncompressed() {
}

void RGBAImageUncompressed::detach() {
    data = java::ArrayList<char>();
}

int RGBAImageUncompressed::getSizeInBytes() const {
    return xSize * ySize * 4 + 2 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void RGBAImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    Image::setArrayAllocator(inArrayAllocatorRef);
    java::ArrayList<char> moved;
    getArrayAllocator()->allocateUint8Buffer(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

bool RGBAImageUncompressed::init(int width, int height) {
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
    return true;
}

bool RGBAImageUncompressed::initNoFill(int width, int height) {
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
    return true;
}

int RGBAImageUncompressed::pixelBaseIndex(int x, int y) const {
    return (ySize - 1 - y) * xSize * BYTES_PER_PIXEL + x * BYTES_PER_PIXEL;
}

void RGBAImageUncompressed::putPixel(int x, int y, char r, char g, char b, char a) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = r;
    data.get(index + 1) = g;
    data.get(index + 2) = b;
    data.get(index + 3) = a;
}

void RGBAImageUncompressed::putPixelA(int x, int y, char r, char g, char b, char a) {
    putPixel(x, y, r, g, b, a);
}

void RGBAImageUncompressed::putPixel(int x, int y, const RGBAPixel* pRef) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = pRef->getR();
    data.get(index + 1) = pRef->getG();
    data.get(index + 2) = pRef->getB();
    data.get(index + 3) = pRef->getA();
}

void RGBAImageUncompressed::putPixelRgb(int x, int y, RGBPixel* pRef) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = pRef->getR();
    data.get(index + 1) = pRef->getG();
    data.get(index + 2) = pRef->getB();
    data.get(index + 3) = (char)255;
}

RGBAPixel* RGBAImageUncompressed::getPixel(int x, int y) const {
    /// OWN: returned to the caller.
    RGBAPixel* p = new RGBAPixel();
    int index = pixelBaseIndex(x, y);
    p->setR(data.get(index));
    p->setG(data.get(index + 1));
    p->setB(data.get(index + 2));
    p->setA(data.get(index + 3));
    return p;
}

RGBPixel* RGBAImageUncompressed::getPixelRgb(int x, int y) const {
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    int index = pixelBaseIndex(x, y);
    p->setR(data.get(index));
    p->setG(data.get(index + 1));
    p->setB(data.get(index + 2));
    return p;
}

RGBAPixel* RGBAImageUncompressed::getPixelRgba(int x, int y) const {
    return getPixel(x, y);
}

void RGBAImageUncompressed::getPixelRgb(int x, int y, RGBPixel* pRef) const {
    int index = pixelBaseIndex(x, y);
    pRef->setR(data.get(index));
    pRef->setG(data.get(index + 1));
    pRef->setB(data.get(index + 2));
}

void RGBAImageUncompressed::getPixelRgba(int x, int y, RGBAPixel* pRef) const {
    int index = pixelBaseIndex(x, y);
    pRef->setR(data.get(index));
    pRef->setG(data.get(index + 1));
    pRef->setB(data.get(index + 2));
    pRef->setA(data.get(index + 3));
}

int RGBAImageUncompressed::getXSize() const {
    return xSize;
}

int RGBAImageUncompressed::getYSize() const {
    return ySize;
}

char* RGBAImageUncompressed::getRawImage() const {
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

int RGBAImageUncompressed::getBytesPerPixel() const {
    return BYTES_PER_PIXEL;
}

char* RGBAImageUncompressed::getRawImageDirectBuffer() {
    return ArrayListStorage::data(data);
}

const char* RGBAImageUncompressed::getRawImageDirectBuffer() const {
    return ArrayListStorage::data(data);
}

void RGBAImageUncompressed::setRawImage(int width, int height, char* imageDataRef) {
    xSize = width;
    ySize = height;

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

RGBAImageUncompressed* RGBAImageUncompressed::clone() const {
    /// OWN: returned to the caller.
    RGBAImageUncompressed* copy = new RGBAImageUncompressed();
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            /// OWN: deleted in this function.
            RGBAPixel* pixel = getPixel(x, y);
            copy->putPixel(x, y, pixel);
            delete pixel;
        }
    }
    return copy;
}

void RGBAImageUncompressed::dispose() {
    Entity::dispose();
}
