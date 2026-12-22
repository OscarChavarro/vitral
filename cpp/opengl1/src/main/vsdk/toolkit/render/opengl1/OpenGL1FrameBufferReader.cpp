#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include <cstddef>
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1FrameBufferReader.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

RGBImageUncompressed* OpenGL1FrameBufferReader::readColor()
{
    GLint v[4]; glGetIntegerv(GL_VIEWPORT, v);
    int w = v[2], h = v[3];
    java::ArrayList<unsigned char> pixels = java::Collections::nCopies<unsigned char>((size_t)w*h*3, (unsigned char)0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(v[0], v[1], w, h, GL_RGB, GL_UNSIGNED_BYTE, ArrayListStorage::data(pixels));
    RGBImageUncompressed* result = new RGBImageUncompressed(); result->initNoFill(w, h);
    for ( int y=0; y<h; ++y ) for ( int x=0; x<w; ++x ) {
        size_t i = ((size_t)y*w+x)*3;
        result->putPixel(x, h-1-y, (char)pixels.get(i), (char)pixels.get(i+1), (char)pixels.get(i+2));
    }
    return result;
}

ZBuffer* OpenGL1FrameBufferReader::readDepth()
{
    GLint v[4]; glGetIntegerv(GL_VIEWPORT, v);
    int w = v[2], h = v[3];
    java::ArrayList<float> pixels = java::Collections::nCopies<float>((size_t)w*h, 0.0f);
    glReadPixels(v[0], v[1], w, h, GL_DEPTH_COMPONENT, GL_FLOAT, ArrayListStorage::data(pixels));
    ZBuffer* result = new ZBuffer(w, h);
    for ( int y=0; y<h; ++y ) for ( int x=0; x<w; ++x ) result->setDepth(x, h-1-y, pixels.get((size_t)y*w+x));
    return result;
}
