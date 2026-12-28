#include <cstdio>

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBAImageUncompressedRenderer.h"
java::HashMap<RGBAImageUncompressed*, GLuint> OpenGL4RGBAImageUncompressedRenderer::compiledImages;
static java::ArrayList<GLuint> compiledTextureIds;

int OpenGL4RGBAImageUncompressedRenderer::activate(RGBAImageUncompressed* img, int unit,
    OpenGL4ImageUploader::Mipmaps mipmaps) {
    if (img == nullptr) {
        return -1;
    }

    GLuint textureId = 0;
    if (compiledImages.containsKey(img)) {
        textureId = *compiledImages.get(img);
    }
    else {
        textureId = upload(img, mipmaps);
        if (textureId == 0) {
            return -1;
        }
        compiledImages.put(img, textureId);
        compiledTextureIds.add(textureId);
    }

    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(GL_TEXTURE_2D, textureId);
    return static_cast<int>(textureId);
}

void OpenGL4RGBAImageUncompressedRenderer::deactivate(RGBAImageUncompressed* img) {
    if (img != nullptr && compiledImages.containsKey(img)) {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void OpenGL4RGBAImageUncompressedRenderer::unload(RGBAImageUncompressed* img) {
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

void OpenGL4RGBAImageUncompressedRenderer::forget(RGBAImageUncompressed* img) {
    if (img != nullptr) {
        compiledImages.remove(img);
    }
}

void OpenGL4RGBAImageUncompressedRenderer::draw(RGBAImageUncompressed* img) {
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

GLuint OpenGL4RGBAImageUncompressedRenderer::upload(RGBAImageUncompressed* img,
    OpenGL4ImageUploader::Mipmaps mipmaps) {
    /// OWN: deleted here, once its identifier is taken.
    OpenGL4Texture* texture =
        OpenGL4ImageUploader::createTexture(*img, mipmaps);
    if (texture == nullptr) {
        fprintf(stderr, "Error: RGBAImageUncompressed has no raw image data\n");
        return 0;
    }
    texture->setFilters(OpenGL4ImageRenderer::minFilterParam(), OpenGL4ImageRenderer::magFilterParam());
    texture->deactivate(0);
    const GLuint textureId = texture->detach();
    delete texture;
    return textureId;
}

void OpenGL4RGBAImageUncompressedRenderer::disposeAll() {
    for (int i = 0; i < compiledTextureIds.size(); i++) {
        GLuint textureId = compiledTextureIds.get(i);
        glDeleteTextures(1, &textureId);
    }
    compiledImages.clear();
    compiledTextureIds.clear();
}
