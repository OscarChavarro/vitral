#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
IndexedColorImageUncompressed::IndexedColorImageUncompressed(RGBColorPalette* colorTable_) :
    data(), xSize(0), ySize(0) {
    if (colorTable_ != nullptr) {
        colorTable = colorTable_;
    } else {
        colorTable = new RGBColorPalette();
    }
}

IndexedColorImageUncompressed::~IndexedColorImageUncompressed() {
    if (colorTable != nullptr) {
        delete colorTable;
        colorTable = nullptr;
    }
}

int IndexedColorImageUncompressed::getSizeInBytes() const {
    return xSize * ySize + 3 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void IndexedColorImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    Image::setArrayAllocator(inArrayAllocatorRef);
    java::ArrayList<char> moved;
    getArrayAllocator()->allocateUint8(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

bool IndexedColorImageUncompressed::init(int width, int height) {
    // As in Java, which cannot create an array of negative size
    if (width < 0 || height < 0) {
        data = java::ArrayList<char>();
        return false;
    }
    try {
        data = java::ArrayList<char>();
        getArrayAllocator()->allocateUint8(data, width * height);
        for (int i = 0; i < width * height; i++) {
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

bool IndexedColorImageUncompressed::initNoFill(int width, int height) {
    // As in Java, which cannot create an array of negative size
    if (width < 0 || height < 0) {
        data = java::ArrayList<char>();
        return false;
    }
    try {
        data = java::ArrayList<char>();
        getArrayAllocator()->allocateUint8(data, width * height);
    } catch (...) {
        data = java::ArrayList<char>();
        return false;
    }
    xSize = width;
    ySize = height;
    return true;
}

int IndexedColorImageUncompressed::pixelBaseIndex(int x, int y) const {
    return xSize * y + x;
}

void IndexedColorImageUncompressed::putPixel(int x, int y, char colorIndex) {
    int index = pixelBaseIndex(x, y);
    if (index >= 0 && index < xSize * ySize) {
        data.get(index) = colorIndex;
    }
}

void IndexedColorImageUncompressed::putPixelRgb(int x, int y, RGBPixel* pRef) {
    int ur = (int)(unsigned char)pRef->getR();
    int ug = (int)(unsigned char)pRef->getG();
    int ub = (int)(unsigned char)pRef->getB();

    ColorRgb c(
        ((double)ur) / 255.0,
        ((double)ug) / 255.0,
        ((double)ub) / 255.0);

    int index = colorTable->selectNearestIndexToRgb(c);
    putPixel(x, y, (char)index);
}

char IndexedColorImageUncompressed::getPixel(int x, int y) const {
    int index = pixelBaseIndex(x, y);
    if (index >= 0 && index < xSize * ySize) {
        return data.get(index);
    }
    return 0;
}

RGBPixel* IndexedColorImageUncompressed::getPixelRgb(int x, int y) const {
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    getPixelRgb(x, y, p);
    return p;
}

void IndexedColorImageUncompressed::getPixelRgb(int x, int y, RGBPixel* pRef) const {
    // Indexes beyond the palette take its last color
    int index = (int)(unsigned char)data.get(pixelBaseIndex(x, y));
    if (index > colorTable->size() - 1) {
        index = colorTable->size() - 1;
    }
    /// OWN: deleted in this function.
    ColorRgb* color = colorTable->getColorAt(index);

    pRef->setR((char)((int)(color->r() * 255.0 + 0.5)));
    pRef->setG((char)((int)(color->g() * 255.0 + 0.5)));
    pRef->setB((char)((int)(color->b() * 255.0 + 0.5)));
    delete color;
}

int IndexedColorImageUncompressed::getXSize() const {
    return xSize;
}

int IndexedColorImageUncompressed::getYSize() const {
    return ySize;
}

RGBColorPalette* IndexedColorImageUncompressed::getColorTable() const {
    return colorTable;
}

void IndexedColorImageUncompressed::setColorTable(RGBColorPalette* colorTable_) {
    if ( colorTable != colorTable_ ) {
        delete colorTable;
    }
    colorTable = colorTable_;
}

char* IndexedColorImageUncompressed::getRawImage() const {
    if (data.size() == 0) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    char* copy = new char[xSize * ySize];
    for (int i = 0; i < xSize * ySize; i++) {
        copy[i] = data.get(i);
    }
    return copy;
}

int IndexedColorImageUncompressed::getBytesPerPixel() const {
    return 1;
}

char* IndexedColorImageUncompressed::getRawImageDirectBuffer() {
    return ArrayListStorage::data(data);
}

const char* IndexedColorImageUncompressed::getRawImageDirectBuffer() const {
    return ArrayListStorage::data(data);
}

bool IndexedColorImageUncompressed::isRawImageFromTop() const {
    return true;
}

void IndexedColorImageUncompressed::setRawImage(int width, int height, char* imageDataRef) {
    xSize = width;
    ySize = height;

    data = java::ArrayList<char>();
    if (imageDataRef != nullptr) {
        int size = width * height;
        getArrayAllocator()->allocateUint8(data, size);
        for (int i = 0; i < size; i++) {
            data.get(i) = imageDataRef[i];
        }
    } else {
        data = java::ArrayList<char>();
    }
}

IndexedColorImageUncompressed* IndexedColorImageUncompressed::clone() const {
    // Every image deletes its palette: the copy has its own one
    /// OWN: handed to `colorTable`.
    RGBColorPalette* palette = new RGBColorPalette();
    palette->init(0);
    for (int i = 0; i < colorTable->size(); i++) {
        /// OWN: deleted in this function.
        ColorRgb* color = colorTable->getColorAt(i);
        palette->addColor(color);
        delete color;
    }
    /// OWN: returned to the caller.
    IndexedColorImageUncompressed* copy = new IndexedColorImageUncompressed(palette);
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            copy->putPixel(x, y, getPixel(x, y));
        }
    }
    return copy;
}

RGBAImageUncompressed* IndexedColorImageUncompressed::exportToRgbaImage() const
{
    /// OWN: returned to the caller.
    RGBAImageUncompressed* copy;
    int xxSize = getXSize();
    int yySize = getYSize();
    int x;
    int y;
    char source;
    RGBAPixel target;

    copy = new RGBAImageUncompressed();
    copy->init(xxSize, yySize);
    target.setA((char)128);
    for ( x = 0; x < xxSize; x++ ) {
        for ( y = 0; y < yySize; y++ ) {
            source = getPixel(x, y);
            target.setR(source);
            target.setG(source);
            target.setB(source);
            copy->putPixel(x, y, &target);
        }
    }

    return copy;
}
