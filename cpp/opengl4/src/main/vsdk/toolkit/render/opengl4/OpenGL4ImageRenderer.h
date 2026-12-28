#ifndef __OPEN_GL_4_IMAGE_RENDERER__
#define __OPEN_GL_4_IMAGE_RENDERER__

#include <glad/gl.h>
#include "java/lang/String.h"

class Image;
class RGBImageUncompressed;
class RGBAImageUncompressed;
class RGBAImageCompressed;

class OpenGL4ImageRenderer {
public:
    enum class TextureFilterMode {
        LINEAR,
        NEAREST
    };

    /**
    The texture of the image, with its mipmap, is the one that the programs
    read from a unit, which is left as the active one. It is made the first
    time, and it lives until `unload`: for textures without their image in
    memory, see `OpenGL4ImageUploader`.
    @return the identifier of the texture, or -1 if it can not be made
    */
    static int activate(Image* img, int unit = 0);
    static void deactivate(Image* img);
    static void unload(Image* img);
    /**
    Forgets the texture of an image without deleting it, because the
    context that owned it is gone (only for `RGBAImageUncompressed`, the
    images of the labels).
    */
    static void forget(Image* img);
    static void draw(Image* img);

    static void drawTexturedQuad(
        GLuint textureId,
        const float* positions,
        int positionCount,
        const float* uvCoordinates,
        int uvCount,
        float diffuseR,
        float diffuseG,
        float diffuseB);

    static void drawTexturedQuad(
        GLuint textureId,
        const float* mvpColumnMajor16,
        const float* positions,
        int positionCount,
        const float* uvCoordinates,
        int uvCount,
        float diffuseR,
        float diffuseG,
        float diffuseB);

    static void setTextureFilterMode(TextureFilterMode mode);
    static TextureFilterMode getTextureFilterMode();

    static GLint minFilterParam();
    static GLint magFilterParam();

    static void setShaderBasePath(const java::String& basePath);
    static java::String getShaderBasePath();

    /**
    Shader loading helpers, shared with `OpenGL4ColorDepthImageRenderer`.
    */
    static java::String readShaderFile(const java::String& filename);
    static GLuint compileShader(const java::String& source, int type);

    static void dispose();

private:

    static TextureFilterMode textureFilterMode;
    static GLuint quadVaoId;
    static GLuint quadPositionVboId;
    static GLuint quadUvVboId;
    static GLuint shaderProgramId;
    static GLint mvpUniformLocation;
    static java::String shaderBasePath;

    static void ensureBuffers();
    static void initializeShaderProgram();
};

#endif
#include "java/lang/String.h"
