#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
ZBuffer::ZBuffer(int width, int height) :
    arrayAllocatorRef(HeapArrayAllocator::getInstance()), xSize(width), ySize(height) {
    getArrayAllocator()->allocateFloat32(depth, xSize * ySize);
    for (int i = 0; i < xSize * ySize; i++) {
        depth.get(i) = 0.0f;
    }
}

ZBuffer::ZBuffer(float* depRef, int width, int height) :
    arrayAllocatorRef(HeapArrayAllocator::getInstance()), xSize(width), ySize(height) {
    getArrayAllocator()->allocateFloat32(depth, xSize * ySize);

    int pos = 0;
    for (int y = ySize - 1; y >= 0; y--) {
        for (int x = 0; x < xSize; x++) {
            depth.get(xSize * y + x) = depRef[pos];
            pos++;
        }
    }
}

ZBuffer::~ZBuffer() {
}

void ZBuffer::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    arrayAllocatorRef = inArrayAllocatorRef;
    ArrayList<float> moved;
    arrayAllocatorRef->allocateFloat32(moved, depth.size());
    for (long int i = 0; i < depth.size(); i++) {
        moved.get(i) = depth.get(i);
    }
    depth = moved;
}

ArrayAllocator *ZBuffer::getArrayAllocator() const
{
    return arrayAllocatorRef;
}

int ZBuffer::getSizeInBytes() const
{
    return xSize * ySize * FLOAT_SIZE_IN_BYTES + 2 * INT_SIZE_IN_BYTES +
        2 * POINTER_SIZE_IN_BYTES;
}

int ZBuffer::getXSize() const {
    return xSize;
}

int ZBuffer::getYSize() const {
    return ySize;
}

float* ZBuffer::getZBuffer() const {
    if (depth.size() == 0) {
        return NULL;
    }
    /// OWN: returned to the caller.
    float* copy = new float[xSize * ySize];
    for (int i = 0; i < xSize * ySize; i++) {
        copy[i] = depth.get(i);
    }
    return copy;
}

float* ZBuffer::getZBufferDirectBuffer() {
    return depth.size() > 0 ? ArrayListStorage<float>::data(depth) : NULL;
}

float ZBuffer::getDepth(int x, int y) const {
    if (x < 0 || x >= xSize || y < 0 || y >= ySize) {
        return 0.0f;
    }
    return depth.get(y * xSize + x);
}

void ZBuffer::setDepth(int x, int y, float value) {
    if (x >= 0 && x < xSize && y >= 0 && y < ySize) {
        depth.get(y * xSize + x) = value;
    }
}

ZBuffer* ZBuffer::clone() const {
    /// OWN: returned to the caller.
    ZBuffer* copy = new ZBuffer(xSize, ySize);
    for (int i = 0; i < xSize * ySize; i++) {
        copy->depth.get(i) = depth.get(i);
    }
    return copy;
}

IndexedColorImageUncompressed* ZBuffer::exportIndexedColorImage() const
{
    /// OWN: returned to the caller.
    IndexedColorImageUncompressed* image = new IndexedColorImageUncompressed();
    image->init(xSize, ySize);
    int pos = 0;
    int val;

    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            float f = depth.get(pos);
            if ( f < 0.0 ) f = 0.0f;
            if ( f > 1.0 ) f = 1.0f;
            val = (int)(f * 255.0);
            image->putPixel(x, y, (char)(val & 0xFF));
            pos++;
        }
    }
    return image;
}

static char colorByte(double component)
{
    int value = (int)(component*256);
    if ( value > 255 ) value = 255;
    if ( value < 0 ) value = 0;
    return (char)value;
}

RGBImageUncompressed* ZBuffer::exportRGBImage(const RGBColorPalette* pRef) const
{
    /// OWN: returned to the caller.
    RGBImageUncompressed* image = new RGBImageUncompressed();
    image->init(xSize, ySize);
    int pos = 0;

    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            float f = depth.get(pos);
            if ( f < 0.0 ) f = 0.0f;
            if ( f > 1.0 ) f = 1.0f;
            /// OWN: deleted in this function.
            ColorRgb* c = pRef->evalLinear(f);
            image->putPixel(x, y,
                colorByte(c->r()), colorByte(c->g()),
                colorByte(c->b()));
            delete c;
            pos++;
        }
    }
    return image;
}

RGBAImageUncompressed* ZBuffer::exportRGBAImage(const RGBColorPalette* pRef) const
{
    /// OWN: returned to the caller.
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    image->init(xSize, ySize);
    int pos = 0;

    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            float f = depth.get(pos);
            if ( f < 0.0 ) f = 0.0f;
            if ( f > 1.0 ) f = 1.0f;
            /// OWN: deleted in this function.
            ColorRgb* c = pRef->evalLinear(f);
            // Opaque, as done by the Java version
            image->putPixelA(x, y,
                colorByte(c->r()), colorByte(c->g()),
                colorByte(c->b()), (char)(unsigned char)255);
            delete c;
            pos++;
        }
    }
    return image;
}

const Class ZBuffer::CLASS = { "ZBuffer", &MediaEntity::CLASS };

const Class *
ZBuffer::getClass() const
{
    return &CLASS;
}
