#include "vsdk/toolkit/media/image/NormalMapTexture.h"
#include <cstdio>

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBImageUncompressedRenderer.h"
java::HashMap<RGBImageUncompressed*, GLuint> OpenGL4RGBImageUncompressedRenderer::compiledImages;
static java::ArrayList<GLuint> compiledTextureIds;

int OpenGL4RGBImageUncompressedRenderer::activate(RGBImageUncompressed* img, int unit,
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

void OpenGL4RGBImageUncompressedRenderer::deactivate(RGBImageUncompressed* img) {
    if (img != nullptr && compiledImages.containsKey(img)) {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void OpenGL4RGBImageUncompressedRenderer::unload(RGBImageUncompressed* img) {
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

void OpenGL4RGBImageUncompressedRenderer::draw(RGBImageUncompressed* img) {
    if (img == nullptr) {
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

    OpenGL4ImageRenderer::drawTexturedQuad(
        (GLuint)textureId,
        positions, 6,
        uvCoordinates, 6,
        1.0f, 1.0f, 1.0f);

    glEnable(GL_DEPTH_TEST);
}

GLuint OpenGL4RGBImageUncompressedRenderer::upload(RGBImageUncompressed* img,
    OpenGL4ImageUploader::Mipmaps mipmaps) {
    /// OWN: deleted here, once its identifier is taken.
    OpenGL4Texture* texture = nullptr;
    /// BORROW: the image itself; never deleted here.
    const NormalMapTexture* normalTexture = dynamic_cast<NormalMapTexture*>(img);
    if (normalTexture != nullptr && img->getXSize() > 0 && img->getYSize() > 0) {
        texture = new OpenGL4Texture(GL_TEXTURE_2D, GL_RGB32F, img->getXSize(), img->getYSize(), 1,
            MipmapSizes::computeLevelCount(img->getXSize(), img->getYSize()));
        texture->write(0, 0, GL_RGB, GL_FLOAT, normalTexture->getFloatSamples());
        texture->makeLevels();
    }
    else if (normalTexture == nullptr) {
        texture = OpenGL4ImageUploader::createTexture(*img, mipmaps);
    }
    if (texture == nullptr) {
        fprintf(stderr, "Error: RGBImageUncompressed has no raw image data\n");
        return 0;
    }
    texture->setFilters(OpenGL4ImageRenderer::minFilterParam(), OpenGL4ImageRenderer::magFilterParam());
    texture->setBorder(GL_CLAMP_TO_EDGE);
    texture->deactivate(0);
    const GLuint textureId = texture->detach();
    delete texture;
    return textureId;
}

void OpenGL4RGBImageUncompressedRenderer::disposeAll() {
    for (int i = 0; i < compiledTextureIds.size(); i++) {
        GLuint textureId = compiledTextureIds.get(i);
        glDeleteTextures(1, &textureId);
    }
    compiledImages.clear();
    compiledTextureIds.clear();
}
