#include <stdio.h>

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Loader.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RGBImageUncompressedRenderer.h"
HashMap<RGBImageUncompressed*, GLuint> OpenGL1RGBImageUncompressedRenderer::compiledImages;
static ArrayList<GLuint> compiledTextureIds;

int OpenGL1RGBImageUncompressedRenderer::activate(RGBImageUncompressed* img) {
    if (img == NULL) {
        return -1;
    }

    GLuint textureId = 0;
    if (!compiledImages.containsKey(img)) {
        textureId = upload(img);
        compiledImages.put(img, textureId);
        compiledTextureIds.add(textureId);
    }
    else {
        textureId = *compiledImages.get(img);
    }

    glBindTexture(GL_TEXTURE_2D, textureId);
    return ((int)(textureId));
}

void OpenGL1RGBImageUncompressedRenderer::deactivate(RGBImageUncompressed* img) {
    if (img != NULL && compiledImages.containsKey(img)) {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void OpenGL1RGBImageUncompressedRenderer::unload(RGBImageUncompressed* img) {
    if (img == NULL) {
        return;
    }

    if (!compiledImages.containsKey(img)) {
        return;
    }
    GLuint textureId = *compiledImages.get(img);

    glDeleteTextures(1, &textureId);
    compiledImages.remove(img);
}

void OpenGL1RGBImageUncompressedRenderer::draw(RGBImageUncompressed* img) {
    if (img == NULL) {
        return;
    }

    int textureId = activate(img);
    if (textureId <= 0) {
        return;
    }

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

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

    glEnable(GL_DEPTH_TEST);
}

GLuint OpenGL1RGBImageUncompressedRenderer::upload(RGBImageUncompressed* img) {
    if (img == NULL) {
        return 0;
    }

    if (img->getRawImage() == NULL) {
        fprintf(stderr, "Error: RGBImageUncompressed has no raw image data\n");
        return 0;
    }

    if (img->getXSize() <= 0 || img->getYSize() <= 0) {
        fprintf(stderr, "Error: RGBImageUncompressed has invalid dimensions: %d x %d\n",
                img->getXSize(), img->getYSize());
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
        GL_RGB8,
        img->getXSize(),
        img->getYSize(),
        GL_RGB,
        GL_UNSIGNED_BYTE,
        img->getRawImage());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL1ImageRenderer::magFilterParam());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL1ImageRenderer::minFilterParam());
    // OpenGL 1.1 (i.e. Mesa 2.2) has no GL_CLAMP_TO_EDGE
    GLint wrap = OpenGL1Loader::offersOpenGL12() ? GL_CLAMP_TO_EDGE : GL_CLAMP;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);

    glBindTexture(GL_TEXTURE_2D, 0);

    return textureId;
}

void OpenGL1RGBImageUncompressedRenderer::disposeAll() {
    for (int i = 0; i < compiledTextureIds.size(); i++) {
        GLuint textureId = compiledTextureIds.get(i);
        glDeleteTextures(1, &textureId);
    }
    compiledImages.clear();
    compiledTextureIds.clear();
}
