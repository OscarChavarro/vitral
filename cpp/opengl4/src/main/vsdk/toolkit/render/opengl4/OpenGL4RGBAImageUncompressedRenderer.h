#ifndef __OPEN_GL_4_RGBA_IMAGE_UNCOMPRESSED_RENDERER__
#define __OPEN_GL_4_RGBA_IMAGE_UNCOMPRESSED_RENDERER__

#include "java/util/HashMap.h"
#include <glad/gl.h>
class RGBAImageUncompressed;

class OpenGL4RGBAImageUncompressedRenderer {
public:
    static int activate(RGBAImageUncompressed* img);
    static void deactivate(RGBAImageUncompressed* img);
    static void unload(RGBAImageUncompressed* img);
    /**
    Forgets the texture of an image without deleting it, because the
    context that owned it is gone.
    */
    static void forget(RGBAImageUncompressed* img);
    static void draw(RGBAImageUncompressed* img);

    static void disposeAll();

private:
    static java::HashMap<RGBAImageUncompressed*, GLuint> compiledImages;
    static GLuint upload(RGBAImageUncompressed* img);
};

#endif
