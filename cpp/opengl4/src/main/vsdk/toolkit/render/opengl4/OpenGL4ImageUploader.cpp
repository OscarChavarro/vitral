#include "vsdk/toolkit/render/opengl4/OpenGL4ImageUploader.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"
#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"

#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT3_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT5_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#endif

GLenum
OpenGL4ImageUploader::findDataFormat(int bytesPerPixel)
{
    const GLenum formats[] = {GL_RED, GL_RG, GL_RGB, GL_RGBA};
    return formats[bytesPerPixel - 1];
}

GLenum
OpenGL4ImageUploader::findFormat(int bytesPerPixel)
{
    const GLenum formats[] = {GL_R8, GL_RG8, GL_RGB8, GL_RGBA8};
    return formats[bytesPerPixel - 1];
}

GLenum
OpenGL4ImageUploader::findCompressedFormat(int compressionFormat)
{
    switch ( compressionFormat ) {
      case RGBAImageCompressed::COMPRESSION_DXT1:
        return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
      case RGBAImageCompressed::COMPRESSION_DXT3:
        return GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
      case RGBAImageCompressed::COMPRESSION_DXT5:
        return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
      default:
        return 0;
    }
}

bool
OpenGL4ImageUploader::isCompressionSupported()
{
    return OpenGL4Loader::isExtensionSupported("GL_EXT_texture_compression_s3tc") ||
        OpenGL4Loader::isExtensionSupported("GL_ANGLE_texture_compression_dxt1") ||
        OpenGL4Loader::isExtensionSupported("GL_ANGLE_texture_compression_dxt3") ||
        OpenGL4Loader::isExtensionSupported("GL_ANGLE_texture_compression_dxt5");
}

OpenGL4Texture *
OpenGL4ImageUploader::createTexture(GLenum target, int width, int height, int bytesPerPixel, Mipmaps mipmaps)
{
    const int levelCount = mipmaps == Mipmaps::NONE ? 1 : MipmapSizes::computeLevelCount(width, height);
    /// OWN: returned to the caller.
    OpenGL4Texture *texture =
        new OpenGL4Texture(target, findFormat(bytesPerPixel), width, height, 1, levelCount);
    if ( bytesPerPixel == 1 ) {
        texture->setSwizzle(GL_RED, GL_RED, GL_RED, GL_ONE);
    }
    else if ( bytesPerPixel == 2 ) {
        texture->setSwizzle(GL_RED, GL_RED, GL_RED, GL_GREEN);
    }
    return texture;
}

void
OpenGL4ImageUploader::write(const Image &image, int layer, Mipmaps mipmaps, OpenGL4Texture &texture, bool fromTop)
{
    const GLenum dataFormat = findDataFormat(image.getBytesPerPixel());
    /// OWN: deleted here; null while the level is the image itself.
    const Image *made = image.isRawImageFromTop() == fromTop ? nullptr : ImageOperations::createReversed(image);
    const bool here = mipmaps == Mipmaps::ROUNDED_DOWN || mipmaps == Mipmaps::ROUNDED_NEAREST;
    const int levelCount = here ? texture.getLevelCount() : 1;
    for ( int level = 0; level < levelCount; level++ ) {
        const Image &source = made == nullptr ? image : *made;
        texture.write(level, layer, dataFormat, GL_UNSIGNED_BYTE, source.getRawImageDirectBuffer());
        if ( level + 1 < levelCount ) {
            const Image *smaller = ImageOperations::halve(source,
                mipmaps == Mipmaps::ROUNDED_DOWN ? ImageOperations::Rounding::DOWN : ImageOperations::Rounding::NEAREST);
            delete made;
            made = smaller;
        }
    }
    delete made;
    if ( mipmaps == Mipmaps::HARDWARE ) {
        texture.makeLevels();
    }
}

OpenGL4Texture *
OpenGL4ImageUploader::createTexture(const Image &image, Mipmaps mipmaps, bool fromTop)
{
    if ( image.getRawImageDirectBuffer() == nullptr || image.getBytesPerPixel() < 1 ) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    OpenGL4Texture *texture =
        createTexture(GL_TEXTURE_2D, image.getXSize(), image.getYSize(), image.getBytesPerPixel(), mipmaps);
    write(image, 0, mipmaps, *texture, fromTop);
    return texture;
}

OpenGL4Texture *
OpenGL4ImageUploader::createCubeMap(const Image *const *sidesRef, Mipmaps mipmaps)
{
    const int size = sidesRef[0]->getXSize();
    const int bytesPerPixel = sidesRef[0]->getBytesPerPixel();
    for ( int i = 0; i < OpenGL4Texture::CUBE_SIDE_COUNT; i++ ) {
        const Image &side = *sidesRef[i];
        if ( side.getXSize() != size || side.getYSize() != size || side.getBytesPerPixel() != bytesPerPixel ||
             bytesPerPixel < 1 || side.getRawImageDirectBuffer() == nullptr ) {
            return nullptr;
        }
    }
    /// OWN: returned to the caller.
    OpenGL4Texture *texture = createTexture(GL_TEXTURE_CUBE_MAP, size, size, bytesPerPixel, mipmaps);
    for ( int i = 0; i < OpenGL4Texture::CUBE_SIDE_COUNT; i++ ) {
        // The graphics card makes the levels when all the sides are there
        write(*sidesRef[i], i, mipmaps == Mipmaps::HARDWARE ? Mipmaps::NONE : mipmaps, *texture);
    }
    if ( mipmaps == Mipmaps::HARDWARE ) {
        texture->makeLevels();
    }
    texture->setBorder(GL_CLAMP_TO_EDGE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    return texture;
}

OpenGL4Texture *
OpenGL4ImageUploader::createCubeMap(const CubeMapBackground &background, Mipmaps mipmaps)
{
    const int places[OpenGL4Texture::CUBE_SIDE_COUNT] = {CubeMapBackground::RIGHT, CubeMapBackground::LEFT,
        CubeMapBackground::UP, CubeMapBackground::DOWN, CubeMapBackground::BACK, CubeMapBackground::FRONT};
    /// OWN: elements deleted here.
    const Image *faces[OpenGL4Texture::CUBE_SIDE_COUNT];
    bool correct = true;
    for ( int i = 0; i < OpenGL4Texture::CUBE_SIDE_COUNT; i++ ) {
        faces[i] = background.createCubeMapFace(places[i]);
        correct = correct && faces[i] != nullptr;
    }
    /// OWN: returned to the caller.
    OpenGL4Texture *texture = correct ? createCubeMap(faces, mipmaps) : nullptr;
    for ( int i = 0; i < OpenGL4Texture::CUBE_SIDE_COUNT; i++ ) {
        delete faces[i];
    }
    return texture;
}

void
OpenGL4ImageUploader::write(const java::ArrayList<RGBAImageCompressed *> &levels, int layer, OpenGL4Texture &texture)
{
    for ( int i = 0; i < levels.size() && i < texture.getLevelCount(); i++ ) {
        const RGBAImageCompressed &level = *levels.get(i);
        texture.writeCompressed(i, layer, level.getCompressedDataSize(), level.getRawImageDirectBuffer());
    }
}

OpenGL4Texture *
OpenGL4ImageUploader::createTexture(const java::ArrayList<RGBAImageCompressed *> &levels)
{
    if ( levels.isEmpty() || !isCompressionSupported() ) {
        return nullptr;
    }
    const RGBAImageCompressed &first = *levels.get(0);
    const GLenum format = findCompressedFormat(first.getCompressionFormat());
    if ( format == 0 ) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    OpenGL4Texture *texture = new OpenGL4Texture(
        GL_TEXTURE_2D, format, first.getXSize(), first.getYSize(), 1, static_cast<int>(levels.size()));
    write(levels, 0, *texture);
    return texture;
}
