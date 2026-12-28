#include "vsdk/toolkit/render/opengl4/OpenGL4Texture.h"

#include "vsdk/toolkit/media/image/MipmapSizes.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

#ifndef GL_COMPRESSED_SRGB_S3TC_DXT1_EXT
#define GL_COMPRESSED_SRGB_S3TC_DXT1_EXT 0x8C4C
#define GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT 0x8C4F
#endif

OpenGL4Texture::OpenGL4Texture(GLenum target, GLenum format, int width, int height, int depth, int levelCount):
    target(target),
    format(format),
    width(width),
    height(height),
    depth(depth),
    levelCount(levelCount),
    identifier(0)
{
    glGenTextures(1, &identifier);
    activate(0);
    // Compressed pictures get their memory with their data, but the ones of an
    // array
    if ( hasLayers() || !isCompressed(format) ) {
        for ( int i = 0; i < levelCount; i++ ) {
            makeLevel(i);
        }
    }
    glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, levelCount - 1);
    if ( isInteger(format) ) {
        setFilters(GL_NEAREST, GL_NEAREST);
    } else {
        setFilters(levelCount > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR, GL_LINEAR);
    }
}

OpenGL4Texture::~OpenGL4Texture()
{
    glDeleteTextures(1, &identifier);
}

void
OpenGL4Texture::makeLevel(int level) const
{
    // Any kind of data that the format accepts, as there is none
    GLenum dataFormat = GL_RGBA;
    GLenum dataType = GL_UNSIGNED_BYTE;
    if ( isDepth(format) ) {
        dataFormat = GL_DEPTH_COMPONENT;
        dataType = GL_FLOAT;
    } else if ( hasStencil() ) {
        dataFormat = GL_DEPTH_STENCIL;
        dataType = GL_FLOAT_32_UNSIGNED_INT_24_8_REV;
    } else if ( isInteger(format) ) {
        dataFormat = GL_RGBA_INTEGER;
    }
    const GLint internalFormat = static_cast<GLint>(format);
    const int levelWidth = MipmapSizes::computeSide(width, level);
    const int levelHeight = MipmapSizes::computeSide(height, level);
    if ( hasLayers() ) {
        glTexImage3D(target, level, internalFormat, levelWidth, levelHeight, getLevelDepth(level), 0, dataFormat,
            dataType, nullptr);
        return;
    }
    const int pictureCount = target == GL_TEXTURE_CUBE_MAP ? CUBE_SIDE_COUNT : 1;
    for ( int i = 0; i < pictureCount; i++ ) {
        glTexImage2D(
            getPictureTarget(i), level, internalFormat, levelWidth, levelHeight, 0, dataFormat, dataType, nullptr);
    }
}

bool
OpenGL4Texture::isDepth(GLenum format)
{
    return format == GL_DEPTH_COMPONENT16 || format == GL_DEPTH_COMPONENT24 || format == GL_DEPTH_COMPONENT32 ||
        format == GL_DEPTH_COMPONENT32F;
}

bool
OpenGL4Texture::isInteger(GLenum format)
{
    // The two groups of numbers of these names: from three to four parts, and
    // of one and two
    return (format >= GL_RGBA32UI && format <= GL_RGB8I) || (format >= GL_R8I && format <= GL_RG32UI);
}

bool
OpenGL4Texture::isCompressed(GLenum format)
{
    // Three groups of names: of plain colors, of the ones of a screen, and of one or two numbers
    return (format >= GL_COMPRESSED_RGB_S3TC_DXT1_EXT && format <= GL_COMPRESSED_RGBA_S3TC_DXT5_EXT) ||
        (format >= GL_COMPRESSED_SRGB_S3TC_DXT1_EXT && format <= GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT) ||
        (format >= GL_COMPRESSED_RED_RGTC1 && format <= GL_COMPRESSED_SIGNED_RG_RGTC2);
}

bool
OpenGL4Texture::hasStencil() const
{
    return format == GL_DEPTH32F_STENCIL8;
}

bool
OpenGL4Texture::hasLayers() const
{
    return target == GL_TEXTURE_3D || target == GL_TEXTURE_2D_ARRAY;
}

int
OpenGL4Texture::getLevelDepth(int level) const
{
    return target == GL_TEXTURE_3D ? MipmapSizes::computeSide(depth, level) : depth;
}

GLenum
OpenGL4Texture::getPictureTarget(int layer) const
{
    return target == GL_TEXTURE_CUBE_MAP ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(layer) : target;
}

GLenum
OpenGL4Texture::getTarget() const
{
    return target;
}

GLuint
OpenGL4Texture::getIdentifier() const
{
    return identifier;
}

int
OpenGL4Texture::getWidth() const
{
    return width;
}

int
OpenGL4Texture::getHeight() const
{
    return height;
}

int
OpenGL4Texture::getDepth() const
{
    return depth;
}

int
OpenGL4Texture::getLevelCount() const
{
    return levelCount;
}

void
OpenGL4Texture::activate(int unit) const
{
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(target, identifier);
}

void
OpenGL4Texture::deactivate(int unit) const
{
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(target, 0);
}

GLuint
OpenGL4Texture::detach()
{
    const GLuint detached = identifier;
    identifier = 0;
    return detached;
}

void
OpenGL4Texture::write(int level, int layer, GLenum dataFormat, GLenum dataType, const void *dataRef)
{
    const int levelWidth = MipmapSizes::computeSide(width, level);
    const int levelHeight = MipmapSizes::computeSide(height, level);
    activate(0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if ( hasLayers() ) {
        glTexSubImage3D(target, level, 0, 0, layer, levelWidth, levelHeight, 1, dataFormat, dataType, dataRef);
    } else {
        glTexSubImage2D(
            getPictureTarget(layer), level, 0, 0, levelWidth, levelHeight, dataFormat, dataType, dataRef);
    }
}

void
OpenGL4Texture::writeVolume(int level, GLenum dataFormat, GLenum dataType, const void *dataRef)
{
    activate(0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage3D(target, level, 0, 0, 0,
        MipmapSizes::computeSide(width, level),
        MipmapSizes::computeSide(height, level), getLevelDepth(level),
        dataFormat, dataType, dataRef);
}

void
OpenGL4Texture::writeCompressed(int level, int layer, int size, const void *dataRef)
{
    const int levelWidth = MipmapSizes::computeSide(width, level);
    const int levelHeight = MipmapSizes::computeSide(height, level);
    activate(0);
    if ( hasLayers() ) {
        glCompressedTexSubImage3D(target, level, 0, 0, layer, levelWidth, levelHeight, 1, format, size, dataRef);
    } else {
        glCompressedTexImage2D(getPictureTarget(layer), level, format, levelWidth, levelHeight, 0, size, dataRef);
    }
}

void
OpenGL4Texture::setFilters(GLint smaller, GLint larger)
{
    activate(0);
    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, smaller);
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, larger);
}

void
OpenGL4Texture::setBorder(GLint border)
{
    setBorder(border, border, border);
}

void
OpenGL4Texture::setBorder(GLint borderS, GLint borderT, GLint borderR)
{
    activate(0);
    glTexParameteri(target, GL_TEXTURE_WRAP_S, borderS);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, borderT);
    glTexParameteri(target, GL_TEXTURE_WRAP_R, borderR);
}

void
OpenGL4Texture::setAnisotropy(float largest)
{
    if ( !OpenGL4Loader::isExtensionSupported("GL_EXT_texture_filter_anisotropic") ) {
        return;
    }
    GLfloat offered = 1.0F;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &offered);
    activate(0);
    glTexParameterf(target, GL_TEXTURE_MAX_ANISOTROPY_EXT, largest < offered ? largest : offered);
}

void
OpenGL4Texture::setSwizzle(GLint red, GLint green, GLint blue, GLint alpha)
{
    const GLint channels[] = {red, green, blue, alpha};
    activate(0);
    glTexParameteriv(target, GL_TEXTURE_SWIZZLE_RGBA, channels);
}

void
OpenGL4Texture::makeLevels()
{
    activate(0);
    glGenerateMipmap(target);
}
