#include <cstdio>

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBAImageCompressedRenderer.h"
java::HashMap<RGBAImageCompressed*, GLuint> OpenGL4RGBAImageCompressedRenderer::compiledImages;
static java::ArrayList<GLuint> compiledTextureIds;

int OpenGL4RGBAImageCompressedRenderer::activate(RGBAImageCompressed* img, int unit) {
    java::ArrayList<RGBAImageCompressed*> levels;
    if (img != nullptr) {
        levels.add(img);
    }
    return activate(levels, unit);
}

int OpenGL4RGBAImageCompressedRenderer::activate(
    const java::ArrayList<RGBAImageCompressed*>& levels, int unit) {
    if (levels.isEmpty() || levels.get(0) == nullptr) {
        return -1;
    }
    RGBAImageCompressed* img = levels.get(0);

    GLuint textureId = 0;
    if (compiledImages.containsKey(img)) {
        textureId = *compiledImages.get(img);
    }
    else {
        textureId = upload(levels);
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

/// A mipmap of a single level is completed by the graphics card
OpenGL4Texture* OpenGL4RGBAImageCompressedRenderer::createCompressed(
    const java::ArrayList<RGBAImageCompressed*>& levels) {
    if (levels.size() > 1) {
        return OpenGL4ImageUploader::createTexture(levels);
    }
    const RGBAImageCompressed& image = *levels.get(0);
    const GLenum format = OpenGL4ImageUploader::findCompressedFormat(image.getCompressionFormat());
    if (format == 0) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    OpenGL4Texture* texture = new OpenGL4Texture(GL_TEXTURE_2D, format, image.getXSize(), image.getYSize(), 1,
        MipmapSizes::computeLevelCount(image.getXSize(), image.getYSize()));
    OpenGL4ImageUploader::write(levels, 0, *texture);
    texture->makeLevels();
    return texture;
}

OpenGL4Texture* OpenGL4RGBAImageCompressedRenderer::createDecompressed(
    const java::ArrayList<RGBAImageCompressed*>& levels) {
    fprintf(stderr, "Warning: S3TC extension not available; decoding compressed texture in CPU.\n");
    /// OWN: returned to the caller.
    OpenGL4Texture* texture = nullptr;
    for (int i = 0; i < levels.size(); i++) {
        /// OWN: deleted here.
        const RGBAImageUncompressed* image = ImageOperations::decompress(*levels.get(i));
        if (image->getRawImageDirectBuffer() == nullptr) {
            delete image;
            delete texture;
            return nullptr;
        }
        if (levels.size() == 1) {
            texture = OpenGL4ImageUploader::createTexture(*image, OpenGL4ImageUploader::Mipmaps::HARDWARE);
        }
        else {
            if (texture == nullptr) {
                texture = new OpenGL4Texture(GL_TEXTURE_2D, GL_RGBA8, image->getXSize(), image->getYSize(), 1,
                    static_cast<int>(levels.size()));
            }
            texture->write(i, 0, GL_RGBA, GL_UNSIGNED_BYTE, image->getRawImageDirectBuffer());
        }
        delete image;
    }
    return texture;
}

GLuint OpenGL4RGBAImageCompressedRenderer::upload(const java::ArrayList<RGBAImageCompressed*>& levels) {
    if (levels.get(0)->getCompressedDataSize() <= 0) {
        fprintf(stderr, "Error: invalid compressed texture size\n");
        return 0;
    }
    /// OWN: deleted here, once its identifier is taken.
    OpenGL4Texture* texture = OpenGL4ImageUploader::isCompressionSupported() ? createCompressed(levels) : nullptr;
    if (texture == nullptr) {
        texture = createDecompressed(levels);
    }
    if (texture == nullptr) {
        return 0;
    }
    texture->setFilters(OpenGL4ImageRenderer::minFilterParam(), OpenGL4ImageRenderer::magFilterParam());
    texture->deactivate(0);
    const GLuint textureId = texture->detach();
    delete texture;
    return textureId;
}

void OpenGL4RGBAImageCompressedRenderer::disposeAll() {
    for (int i = 0; i < compiledTextureIds.size(); i++) {
        GLuint textureId = compiledTextureIds.get(i);
        glDeleteTextures(1, &textureId);
    }
    compiledImages.clear();
    compiledTextureIds.clear();
}
