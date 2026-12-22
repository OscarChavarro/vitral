#include <cstdio>

#include <java/lang/Math.h>
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBAImageCompressedRenderer.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT3_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT5_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#endif
java::HashMap<RGBAImageCompressed*, GLuint> OpenGL4RGBAImageCompressedRenderer::compiledImages;
static java::ArrayList<GLuint> compiledTextureIds;

int OpenGL4RGBAImageCompressedRenderer::activate(RGBAImageCompressed* img) {
    if (img == nullptr) {
        return -1;
    }

    GLuint textureId = 0;
    if (compiledImages.containsKey(img)) {
        textureId = *compiledImages.get(img);
    }
    else {
        textureId = upload(img);
        if (textureId == 0) {
            return -1;
        }
        compiledImages.put(img, textureId);
        compiledTextureIds.add(textureId);
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureId);
    return static_cast<int>(textureId);
}

void OpenGL4RGBAImageCompressedRenderer::deactivate(RGBAImageCompressed* img) {
    if (img != nullptr && compiledImages.containsKey(img)) {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void OpenGL4RGBAImageCompressedRenderer::unload(RGBAImageCompressed* img) {
    if (img == nullptr) {
        return;
    }

    GLuint textureId = 0;
    if (compiledImages.containsKey(img)) {
        textureId = *compiledImages.get(img);
    }
    else {
        return;
    }

    glDeleteTextures(1, &textureId);
    compiledImages.remove(img);
}

void OpenGL4RGBAImageCompressedRenderer::draw(RGBAImageCompressed* img) {
    if (img == nullptr) {
        return;
    }

    int textureId = activate(img);
    if (textureId <= 0) {
        return;
    }

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float positions[] = {
        -1.0f, -1.0f, 0.0f,
         1.0f, -1.0f, 0.0f,
         1.0f,  1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f,
         1.0f,  1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f
    };
    float uvCoordinates[] = {
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f
    };

    OpenGL4ImageRenderer::drawTexturedQuad(
        (GLuint)textureId,
        positions, 6,
        uvCoordinates, 6,
        1.0f, 1.0f, 1.0f);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

GLuint OpenGL4RGBAImageCompressedRenderer::upload(RGBAImageCompressed* img) {
    if (img == nullptr) {
        return 0;
    }

    int imageSize = img->getCompressedDataSize();
    if (imageSize <= 0) {
        fprintf(stderr, "Error: invalid compressed texture size\n");
        return 0;
    }

    const bool s3tcAvailable =
        OpenGL4Loader::isExtensionSupported("GL_EXT_texture_compression_s3tc") ||
        OpenGL4Loader::isExtensionSupported("GL_ANGLE_texture_compression_dxt1") ||
        OpenGL4Loader::isExtensionSupported("GL_ANGLE_texture_compression_dxt3") ||
        OpenGL4Loader::isExtensionSupported("GL_ANGLE_texture_compression_dxt5");

    int internalFormat = toOpenGlInternalFormat(img->getCompressionFormat());

    GLuint textureId = 0;
    glGenTextures(1, &textureId);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (s3tcAvailable && internalFormat != 0) {
        glCompressedTexImage2D(
            GL_TEXTURE_2D,
            0,
            static_cast<GLenum>(internalFormat),
            img->getXSize(),
            img->getYSize(),
            0,
            imageSize,
            img->getRawImageDirectBuffer());
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else {
        fprintf(stderr, "Warning: S3TC extension not available; decoding compressed texture in CPU.\n");
        java::ArrayList<unsigned char> rgba = img->decompressToRgba();
        if (rgba.size() == 0) {
            glDeleteTextures(1, &textureId);
            glBindTexture(GL_TEXTURE_2D, 0);
            return 0;
        }

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA8,
            img->getXSize(),
            img->getYSize(),
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            ArrayListStorage::data(rgba));
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL4ImageRenderer::magFilterParam());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL4ImageRenderer::minFilterParam());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(GL_TEXTURE_2D, 0);
    return textureId;
}

int OpenGL4RGBAImageCompressedRenderer::toOpenGlInternalFormat(int compressionFormat) {
    if (compressionFormat == RGBAImageCompressed::COMPRESSION_DXT1) {
        return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
    }
    if (compressionFormat == RGBAImageCompressed::COMPRESSION_DXT3) {
        return GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
    }
    if (compressionFormat == RGBAImageCompressed::COMPRESSION_DXT5) {
        return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
    }
    return 0;
}

void OpenGL4RGBAImageCompressedRenderer::disposeAll() {
    for (int i = 0; i < compiledTextureIds.size(); i++) {
        GLuint textureId = compiledTextureIds.get(i);
        glDeleteTextures(1, &textureId);
    }
    compiledImages.clear();
    compiledTextureIds.clear();
}
