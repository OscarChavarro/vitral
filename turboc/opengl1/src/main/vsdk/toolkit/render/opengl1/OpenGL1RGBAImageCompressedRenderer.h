#ifndef __OPN_GL_1_RGBA_IMG_CMPR_RNDR__
#define __OPN_GL_1_RGBA_IMG_CMPR_RNDR__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
class RGBAImageCompressed;

class OpenGL1RGBAImageCompressedRenderer {
public:
    static int activate(RGBAImageCompressed* img);
    static void deactivate(RGBAImageCompressed* img);
    static void unload(RGBAImageCompressed* img);
    static void draw(RGBAImageCompressed* img);

    static void disposeAll();

private:
    static HashMap<RGBAImageCompressed*, GLuint> compiledImages;
    static GLuint upload(RGBAImageCompressed* img);
};

#endif
