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

    static int activate(Image* img);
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
