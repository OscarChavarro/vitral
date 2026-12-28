#ifndef __OPEN_GL_4_RGBA_IMAGE_UNCOMPRESSED_RENDERER__
#define __OPEN_GL_4_RGBA_IMAGE_UNCOMPRESSED_RENDERER__

#include "java/util/HashMap.h"
#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.h"
class RGBAImageUncompressed;

class OpenGL4RGBAImageUncompressedRenderer {
public:
    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @param mipmaps where the smaller levels come from when the texture is made
    @return the identifier of the texture, made the first time that the image
    is activated, or -1 if it can not be made
    */
    static int activate(RGBAImageUncompressed* img, int unit = 0,
        OpenGL4ImageUploader::Mipmaps mipmaps = OpenGL4ImageUploader::Mipmaps::HARDWARE);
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
    static GLuint upload(RGBAImageUncompressed* img, OpenGL4ImageUploader::Mipmaps mipmaps);
};

#endif
