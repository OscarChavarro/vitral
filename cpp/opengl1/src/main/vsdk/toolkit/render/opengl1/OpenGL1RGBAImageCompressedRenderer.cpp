#include <cstdio>

#include <java/lang/Math.h>
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RGBAImageCompressedRenderer.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
java::HashMap<RGBAImageCompressed*, GLuint> OpenGL1RGBAImageCompressedRenderer::compiledImages;
static java::ArrayList<GLuint> compiledTextureIds;

int OpenGL1RGBAImageCompressedRenderer::activate(RGBAImageCompressed* img) {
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

    glBindTexture(GL_TEXTURE_2D, textureId);
    return static_cast<int>(textureId);
}

void OpenGL1RGBAImageCompressedRenderer::deactivate(RGBAImageCompressed* img) {
    if (img != nullptr && compiledImages.containsKey(img)) {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void OpenGL1RGBAImageCompressedRenderer::unload(RGBAImageCompressed* img) {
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

void OpenGL1RGBAImageCompressedRenderer::draw(RGBAImageCompressed* img) {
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

    OpenGL1ImageRenderer::drawTexturedQuad(
        (GLuint)textureId,
        positions, 6,
        uvCoordinates, 6,
        1.0f, 1.0f, 1.0f);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

GLuint OpenGL1RGBAImageCompressedRenderer::upload(RGBAImageCompressed* img) {
    if (img == nullptr) {
        return 0;
    }

    int imageSize = img->getCompressedDataSize();
    if (imageSize <= 0) {
        fprintf(stderr, "Error: invalid compressed texture size\n");
        return 0;
    }

    // OpenGL 1.2 has no compressed textures (glCompressedTexImage2D is
    // OpenGL 1.3): the image is always decoded in the CPU
    java::ArrayList<unsigned char> rgba = img->decompressToRgba();
    if (rgba.size() == 0) {
        return 0;
    }

    GLuint textureId = 0;
    glGenTextures(1, &textureId);

    glBindTexture(GL_TEXTURE_2D, textureId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // OpenGL 1.2 textures have power of two sizes: GLU scales the image
    // and builds its mipmaps
    gluBuild2DMipmaps(
        GL_TEXTURE_2D,
        GL_RGBA8,
        img->getXSize(),
        img->getYSize(),
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        ArrayListStorage::data(rgba));

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL1ImageRenderer::magFilterParam());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL1ImageRenderer::minFilterParam());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(GL_TEXTURE_2D, 0);
    return textureId;
}

void OpenGL1RGBAImageCompressedRenderer::disposeAll() {
    for (int i = 0; i < compiledTextureIds.size(); i++) {
        GLuint textureId = compiledTextureIds.get(i);
        glDeleteTextures(1, &textureId);
    }
    compiledImages.clear();
    compiledTextureIds.clear();
}
