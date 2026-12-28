#ifndef __OPENGL4_IMAGE_UPLOADER__
#define __OPENGL4_IMAGE_UPLOADER__

#include <glad/gl.h>

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4Texture.h"
class CubeMapBackground;
class Image;
class RGBAImageCompressed;

/**
Makes the textures of the images in memory, with the levels of their mipmaps:
the ones that their file has (`ImagePersistenceDds::importLevels`), the ones
that the graphics card makes, or the ones made here, which are the same with
every driver. The image can be deleted once it is in a texture.

A gray image has a texture of one channel (`GL_R8`), and one of gray and alpha
has two (`GL_RG8`): the programs read the gray as red, green and blue.

By default, the bottom row of an image is the one of the coordinate 0, as in
OpenGL.
*/
class OpenGL4ImageUploader {
  public:
    /// Where the smaller levels of a texture come from
    enum class Mipmaps {
        /// There is only the image itself
        NONE,
        /// The graphics card makes them
        HARDWARE,
        /// Means of four pixels, rounded down (`ImageOperations::halve`)
        ROUNDED_DOWN,
        /// Means of four pixels, rounded to the nearest
        ROUNDED_NEAREST
    };

  private:
    OpenGL4ImageUploader();

    static GLenum findDataFormat(int bytesPerPixel);

  public:
    /// @return `GL_R8`, `GL_RG8`, `GL_RGB8` or `GL_RGBA8`
    static GLenum findFormat(int bytesPerPixel);
    /**
    @param compressionFormat `RGBAImageCompressed::COMPRESSION_DXT1`...
    @return `GL_COMPRESSED_RGBA_S3TC_DXT1_EXT`..., or 0 for an unknown one
    */
    static GLenum findCompressedFormat(int compressionFormat);
    /// @return true if the current context has textures compressed with DXT1, DXT3 and DXT5
    static bool isCompressionSupported();

    /**
    The memory for images of that size and that kind of pixels and, unless
    there are no mipmaps, for all their smaller levels.
    @param target `GL_TEXTURE_2D`, `GL_TEXTURE_RECTANGLE` or `GL_TEXTURE_CUBE_MAP`
    @param bytesPerPixel of `Image::getBytesPerPixel`
    */
    /// OWN (return): new object; the caller deletes it while its context is current.
    static OpenGL4Texture *createTexture(GLenum target, int width, int height, int bytesPerPixel, Mipmaps mipmaps);

    /**
    An image and as many smaller levels as the texture has. With
    `Mipmaps::HARDWARE`, the levels of all the layers are made each time.
    @param image with an array of bytes, of the size of the texture
    @param layer slice, picture of the array or side of the cube; 0 for two dimensions
    @param fromTop true if the top row is the one of the coordinate 0, as in Direct3D
    */
    static void write(const Image &image, int layer, Mipmaps mipmaps, OpenGL4Texture &texture, bool fromTop = false);

    /**
    A texture of two dimensions, which repeats at its borders and filters
    between its pixels and its levels.
    @param image with an array of bytes
    @param fromTop true if the top row is the one of the coordinate 0, as in Direct3D
    */
    /// OWN (return): new object, or null if the image is empty or has no array of bytes; the caller
    /// deletes it while its context is current.
    static OpenGL4Texture *createTexture(const Image &image, Mipmaps mipmaps, bool fromTop = false);

    /**
    A cube map which filters through the edges between its sides (it turns on
    `GL_TEXTURE_CUBE_MAP_SEAMLESS` for the whole context).
    @param sidesRef six square images of the same size and kind: +X, -X, +Y, -Y, +Z, -Z
    */
    /// BORROW: `sidesRef`: six images; valid during the call; never deleted here.
    /// OWN (return): new object, or null if they are not such images; the caller deletes it while
    /// its context is current.
    static OpenGL4Texture *createCubeMap(const Image *const *sidesRef, Mipmaps mipmaps);

    /**
    The cube map of a background, in the axes of OpenGL, with y up: a program
    reads what is in the direction (x, y, z) of the background at (x, z, -y)
    (`CubeMapBackground::createCubeMapFace`).
    */
    /// OWN (return): new object, or null if its images are not six square ones of the same size;
    /// the caller deletes it while its context is current.
    static OpenGL4Texture *createCubeMap(const CubeMapBackground &background, Mipmaps mipmaps);

    /**
    The levels of a compressed image in one layer of a texture of its format.
    Those that the texture does not have are not used.
    */
    static void write(const java::ArrayList<RGBAImageCompressed *> &levels, int layer, OpenGL4Texture &texture);

    /**
    A texture of two dimensions which stays compressed. The first row of its
    data is the one of the coordinate 0.
    @param levels from the largest one to the smallest one; only the first one for a texture without
    mipmaps
    */
    /// OWN (return): new object, or null if there are no levels, or the graphics card does not have
    /// their format; the caller deletes it while its context is current.
    static OpenGL4Texture *createTexture(const java::ArrayList<RGBAImageCompressed *> &levels);
};

#endif
