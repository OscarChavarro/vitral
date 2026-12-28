#ifndef __OPENGL4_TEXTURE__
#define __OPENGL4_TEXTURE__

#include <glad/gl.h>

/**
Any texture of the graphics card: of two or three dimensions, a cube or an
array, with the levels of its mipmap. The way it is seen (filters and borders)
is part of it. It must be deleted while its context is current.

All its functions but the ones that only give numbers leave it in a unit:
`activate` those of a drawing just before it. `OpenGL4ImageUploader` makes the
textures of the images in memory.
*/
class OpenGL4Texture {
  private:
    const GLenum target;
    const GLenum format;
    const int width;
    const int height;
    const int depth;
    const int levelCount;
    GLuint identifier;

    OpenGL4Texture(const OpenGL4Texture &other);
    OpenGL4Texture &operator=(const OpenGL4Texture &other);

    static bool isDepth(GLenum format);
    static bool isInteger(GLenum format);
    static bool isCompressed(GLenum format);
    bool hasLayers() const;
    int getLevelDepth(int level) const;
    GLenum getPictureTarget(int layer) const;
    void makeLevel(int level) const;

  public:
    static const int CUBE_SIDE_COUNT = 6;

    /**
    The memory for all its pixels, which have no value yet. It repeats at its
    borders, and filters between its pixels and its levels, but the ones of
    integers.
    @param target `GL_TEXTURE_2D`, `GL_TEXTURE_3D`, `GL_TEXTURE_2D_ARRAY` or
    `GL_TEXTURE_CUBE_MAP`
    @param format with its size: `GL_RGBA8`, `GL_RGBA16F`,
    `GL_DEPTH_COMPONENT32F`, `GL_COMPRESSED_RGBA_S3TC_DXT5_EXT`...
    @param depth slices of three dimensions or pictures of the array; 1 for the
    others
    */
    OpenGL4Texture(GLenum target, GLenum format, int width, int height, int depth = 1, int levelCount = 1);
    ~OpenGL4Texture();

    GLenum getTarget() const;
    GLuint getIdentifier() const;
    int getWidth() const;
    int getHeight() const;
    int getDepth() const;
    int getLevelCount() const;
    /// Its pixels have a depth and the whole number that marks them (`GL_DEPTH32F_STENCIL8`)
    bool hasStencil() const;

    /// The texture is the one that the programs read from that unit, which is left as the active one
    void activate(int unit) const;
    /// Nothing is read from that unit, which is left as the active one
    void deactivate(int unit) const;

    /**
    Leaves the texture without an owner.
    @return its identifier, to be deleted with `glDeleteTextures`
    */
    GLuint detach();

    /**
    One level of one picture.
    @param layer slice, picture of the array or side of the cube; 0 for two
    dimensions
    @param dataFormat `GL_RGBA`, `GL_BGR`, `GL_RED`...
    @param dataType `GL_UNSIGNED_BYTE`, `GL_FLOAT`...
    */
    /// BORROW: `dataRef`: rows without padding, valid during the call; never
    /// deleted here.
    void write(int level, int layer, GLenum dataFormat, GLenum dataType, const void *dataRef);
    /// All the slices of a level of three dimensions, or all the pictures of
    /// the array BORROW: `dataRef`: rows without padding, valid during the
    /// call; never deleted here.
    void writeVolume(int level, GLenum dataFormat, GLenum dataType, const void *dataRef);
    /// BORROW: `dataRef`: `size` bytes in the format of the texture, valid
    /// during the call; never deleted here.
    void writeCompressed(int level, int layer, int size, const void *dataRef);

    /// @param smaller `GL_NEAREST`, `GL_LINEAR`, `GL_LINEAR_MIPMAP_LINEAR`...
    /// @param larger `GL_NEAREST` or `GL_LINEAR`
    void setFilters(GLint smaller, GLint larger);
    /// @param border `GL_REPEAT`, `GL_CLAMP_TO_EDGE`... in all the directions
    void setBorder(GLint border);
    void setBorder(GLint borderS, GLint borderT, GLint borderR);
    /// Nothing if the card does not have it
    void setAnisotropy(float largest);
    /**
    Which channel of the texture the programs read in each one of theirs.
    @param red `GL_RED`, `GL_GREEN`, `GL_BLUE`, `GL_ALPHA`, `GL_ZERO` or `GL_ONE`
    */
    void setSwizzle(GLint red, GLint green, GLint blue, GLint alpha);
    /// The graphics card makes the smaller levels from the first one
    void makeLevels();
};

#endif
