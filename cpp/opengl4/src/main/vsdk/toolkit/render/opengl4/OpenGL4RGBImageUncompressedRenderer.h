#ifndef __OPEN_GL_4_RGB_IMAGE_UNCOMPRESSED_RENDERER__
#define __OPEN_GL_4_RGB_IMAGE_UNCOMPRESSED_RENDERER__

#include "java/util/HashMap.h"
#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.h"
class RGBImageUncompressed;

class OpenGL4RGBImageUncompressedRenderer {
public:
    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @param mipmaps where the smaller levels come from when the texture is made
    @return the identifier of the texture, made the first time that the image
    is activated, or -1 if it can not be made
    */
    static int activate(RGBImageUncompressed* img, int unit = 0,
        OpenGL4ImageUploader::Mipmaps mipmaps = OpenGL4ImageUploader::Mipmaps::HARDWARE);
    static void deactivate(RGBImageUncompressed* img);
    static void unload(RGBImageUncompressed* img);
    static void draw(RGBImageUncompressed* img);

    static void disposeAll();

private:
    static java::HashMap<RGBImageUncompressed*, GLuint> compiledImages;
    static GLuint upload(RGBImageUncompressed* img, OpenGL4ImageUploader::Mipmaps mipmaps);
};

#endif
