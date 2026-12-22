#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1FrameBufferReader.h"
#include "java/util/Collections.h"

RGBImageUncompressed* OpenGL1FrameBufferReader::readColor()
{
    GLint v[4]; glGetIntegerv(GL_VIEWPORT, v);
    int w = v[2], h = v[3];
    ArrayList<unsigned char> pixels(Collections<unsigned char>::nCopies(w*h*3, 0));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(v[0], v[1], w, h, GL_RGB, GL_UNSIGNED_BYTE, ArrayListStorage<unsigned char>::data(pixels));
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
    ArrayList<float> pixels(Collections<float>::nCopies(w*h, 0.0f));
    glReadPixels(v[0], v[1], w, h, GL_DEPTH_COMPONENT, GL_FLOAT, ArrayListStorage<float>::data(pixels));
    ZBuffer* result = new ZBuffer(w, h);
    for ( int y=0; y<h; ++y ) for ( int x=0; x<w; ++x ) result->setDepth(x, h-1-y, pixels.get((size_t)y*w+x));
    return result;
}
