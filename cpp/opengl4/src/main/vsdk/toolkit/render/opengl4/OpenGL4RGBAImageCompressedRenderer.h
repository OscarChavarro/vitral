#ifndef __OPEN_GL_4_RGBA_IMAGE_COMPRESSED_RENDERER__
#define __OPEN_GL_4_RGBA_IMAGE_COMPRESSED_RENDERER__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include <glad/gl.h>
class OpenGL4Texture;
class RGBAImageCompressed;

class OpenGL4RGBAImageCompressedRenderer {
public:
    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @return the identifier of the texture, made the first time that the image
    is activated, or -1 if it can not be made
    */
    static int activate(RGBAImageCompressed* img, int unit = 0);
    /**
    The same, for a texture that has the given levels: without them, the
    graphics card makes the ones of its mipmap.
    @param levels from the image to its smallest version, as
    `ImagePersistenceDds::importLevels` gives them; the first one is the key
    for the other operations. They are used only the first time, and only the
    first one has to live until `unload`
    */
    static int activate(const java::ArrayList<RGBAImageCompressed*>& levels, int unit = 0);
    static void deactivate(RGBAImageCompressed* img);
    static void unload(RGBAImageCompressed* img);
    static void draw(RGBAImageCompressed* img);

    static void disposeAll();

private:
    static java::HashMap<RGBAImageCompressed*, GLuint> compiledImages;
    static GLuint upload(const java::ArrayList<RGBAImageCompressed*>& levels);
    /// OWN (return): new object, or null if it can not be made; the caller deletes it.
    static OpenGL4Texture* createCompressed(const java::ArrayList<RGBAImageCompressed*>& levels);
    /// OWN (return): new object, or null if it can not be made; the caller deletes it.
    static OpenGL4Texture* createDecompressed(const java::ArrayList<RGBAImageCompressed*>& levels);
};

#endif
