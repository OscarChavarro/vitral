package vsdk.toolkit.render.jogl;

import java.nio.Buffer;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.media.image.MipmapSizes;

/**
Any texture of the graphics card: of two or three dimensions, a cube or an
array, with the levels of its mipmap. The way it is seen (filters and borders)
is part of it. It must be disposed while its context is current.

All its methods but the ones that only give numbers leave it in a unit:
`activate` those of a drawing just before it. `Jogl4ImageUploader` makes the
textures of the images in memory.
*/
public class Jogl4Texture
{
    public static final int CUBE_SIDE_COUNT = 6;

    private static final int GL_COMPRESSED_SRGB_S3TC_DXT1_EXT = 0x8C4C;
    private static final int GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT = 0x8C4F;

    private final int target;
    private final int format;
    private final int width;
    private final int height;
    private final int depth;
    private final int levelCount;
    private int identifier;

    /** A texture with one slice and one level. */
    public Jogl4Texture(GL4 gl, int target, int format, int width, int height)
    {
        this(gl, target, format, width, height, 1, 1);
    }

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
    public Jogl4Texture(GL4 gl, int target, int format, int width, int height, int depth, int levelCount)
    {
        this.target = target;
        this.format = format;
        this.width = width;
        this.height = height;
        this.depth = depth;
        this.levelCount = levelCount;
        final int[] identifiers = new int[1];
        gl.glGenTextures(1, identifiers, 0);
        identifier = identifiers[0];
        activate(gl, 0);
        // Compressed pictures get their memory with their data, but the ones of an
        // array
        if ( hasLayers() || !isCompressed(format) ) {
            for ( int i = 0; i < levelCount; i++ ) {
                makeLevel(gl, i);
            }
        }
        gl.glTexParameteri(target, GL4.GL_TEXTURE_MAX_LEVEL, levelCount - 1);
        if ( isInteger(format) ) {
            setFilters(gl, GL4.GL_NEAREST, GL4.GL_NEAREST);
        }
        else {
            setFilters(gl, levelCount > 1 ? GL4.GL_LINEAR_MIPMAP_LINEAR : GL4.GL_LINEAR, GL4.GL_LINEAR);
        }
    }

    /**
    Deletes the texture (the destructor of the C++ port).
    PRE: its context is current.
    */
    public void dispose(GL4 gl)
    {
        if ( identifier != 0 ) {
            gl.glDeleteTextures(1, new int[] { identifier }, 0);
            identifier = 0;
        }
    }

    private void makeLevel(GL4 gl, int level)
    {
        // Any kind of data that the format accepts, as there is none
        int dataFormat = GL4.GL_RGBA;
        int dataType = GL4.GL_UNSIGNED_BYTE;
        if ( isDepth(format) ) {
            dataFormat = GL4.GL_DEPTH_COMPONENT;
            dataType = GL4.GL_FLOAT;
        }
        else if ( hasStencil() ) {
            dataFormat = GL4.GL_DEPTH_STENCIL;
            dataType = GL4.GL_FLOAT_32_UNSIGNED_INT_24_8_REV;
        }
        else if ( isInteger(format) ) {
            dataFormat = GL4.GL_RGBA_INTEGER;
        }
        final int levelWidth = MipmapSizes.computeSide(width, level);
        final int levelHeight = MipmapSizes.computeSide(height, level);
        if ( hasLayers() ) {
            gl.glTexImage3D(target, level, format, levelWidth, levelHeight, getLevelDepth(level), 0, dataFormat,
                dataType, null);
            return;
        }
        final int pictureCount = target == GL4.GL_TEXTURE_CUBE_MAP ? CUBE_SIDE_COUNT : 1;
        for ( int i = 0; i < pictureCount; i++ ) {
            gl.glTexImage2D(
                getPictureTarget(i), level, format, levelWidth, levelHeight, 0, dataFormat, dataType, null);
        }
    }

    private static boolean isDepth(int format)
    {
        return format == GL4.GL_DEPTH_COMPONENT16 || format == GL4.GL_DEPTH_COMPONENT24 ||
            format == GL4.GL_DEPTH_COMPONENT32 || format == GL4.GL_DEPTH_COMPONENT32F;
    }

    private static boolean isInteger(int format)
    {
        // The two groups of numbers of these names: from three to four parts, and
        // of one and two
        return (format >= GL4.GL_RGBA32UI && format <= GL4.GL_RGB8I) ||
            (format >= GL4.GL_R8I && format <= GL4.GL_RG32UI);
    }

    private static boolean isCompressed(int format)
    {
        // Three groups of names: of plain colors, of the ones of a screen, and of one or two numbers
        return (format >= GL4.GL_COMPRESSED_RGB_S3TC_DXT1_EXT && format <= GL4.GL_COMPRESSED_RGBA_S3TC_DXT5_EXT) ||
            (format >= GL_COMPRESSED_SRGB_S3TC_DXT1_EXT && format <= GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT) ||
            (format >= GL4.GL_COMPRESSED_RED_RGTC1 && format <= GL4.GL_COMPRESSED_SIGNED_RG_RGTC2);
    }

    /// Its pixels have a depth and the whole number that marks them (`GL_DEPTH32F_STENCIL8`)
    public boolean hasStencil()
    {
        return format == GL4.GL_DEPTH32F_STENCIL8;
    }

    private boolean hasLayers()
    {
        return target == GL4.GL_TEXTURE_3D || target == GL4.GL_TEXTURE_2D_ARRAY;
    }

    private int getLevelDepth(int level)
    {
        return target == GL4.GL_TEXTURE_3D ? MipmapSizes.computeSide(depth, level) : depth;
    }

    private int getPictureTarget(int layer)
    {
        return target == GL4.GL_TEXTURE_CUBE_MAP ? GL4.GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer : target;
    }

    public int getTarget()
    {
        return target;
    }

    public int getIdentifier()
    {
        return identifier;
    }

    public int getWidth()
    {
        return width;
    }

    public int getHeight()
    {
        return height;
    }

    public int getDepth()
    {
        return depth;
    }

    public int getLevelCount()
    {
        return levelCount;
    }

    /// The texture is the one that the programs read from that unit, which is left as the active one
    public void activate(GL4 gl, int unit)
    {
        gl.glActiveTexture(GL4.GL_TEXTURE0 + unit);
        gl.glBindTexture(target, identifier);
    }

    /// Nothing is read from that unit, which is left as the active one
    public void deactivate(GL4 gl, int unit)
    {
        gl.glActiveTexture(GL4.GL_TEXTURE0 + unit);
        gl.glBindTexture(target, 0);
    }

    /**
    Leaves the texture without an owner.
    @return its identifier, to be deleted with `glDeleteTextures`
    */
    public int detach()
    {
        final int detached = identifier;
        identifier = 0;
        return detached;
    }

    /**
    One level of one picture.
    @param layer slice, picture of the array or side of the cube; 0 for two
    dimensions
    @param dataFormat `GL_RGBA`, `GL_BGR`, `GL_RED`...
    @param dataType `GL_UNSIGNED_BYTE`, `GL_FLOAT`...
    @param dataRef rows without padding
    */
    /// BORROW: `dataRef`: valid during the call.
    public void write(GL4 gl, int level, int layer, int dataFormat, int dataType, Buffer dataRef)
    {
        final int levelWidth = MipmapSizes.computeSide(width, level);
        final int levelHeight = MipmapSizes.computeSide(height, level);
        activate(gl, 0);
        gl.glPixelStorei(GL4.GL_UNPACK_ALIGNMENT, 1);
        if ( hasLayers() ) {
            gl.glTexSubImage3D(target, level, 0, 0, layer, levelWidth, levelHeight, 1, dataFormat, dataType, dataRef);
        }
        else {
            gl.glTexSubImage2D(
                getPictureTarget(layer), level, 0, 0, levelWidth, levelHeight, dataFormat, dataType, dataRef);
        }
    }

    /// All the slices of a level of three dimensions, or all the pictures of
    /// the array
    /// BORROW: `dataRef`: rows without padding, valid during the call.
    public void writeVolume(GL4 gl, int level, int dataFormat, int dataType, Buffer dataRef)
    {
        activate(gl, 0);
        gl.glPixelStorei(GL4.GL_UNPACK_ALIGNMENT, 1);
        gl.glTexSubImage3D(target, level, 0, 0, 0,
            MipmapSizes.computeSide(width, level),
            MipmapSizes.computeSide(height, level), getLevelDepth(level),
            dataFormat, dataType, dataRef);
    }

    /// BORROW: `dataRef`: `size` bytes in the format of the texture, valid
    /// during the call.
    public void writeCompressed(GL4 gl, int level, int layer, int size, Buffer dataRef)
    {
        final int levelWidth = MipmapSizes.computeSide(width, level);
        final int levelHeight = MipmapSizes.computeSide(height, level);
        activate(gl, 0);
        if ( hasLayers() ) {
            gl.glCompressedTexSubImage3D(
                target, level, 0, 0, layer, levelWidth, levelHeight, 1, format, size, dataRef);
        }
        else {
            gl.glCompressedTexImage2D(
                getPictureTarget(layer), level, format, levelWidth, levelHeight, 0, size, dataRef);
        }
    }

    /// @param smaller `GL_NEAREST`, `GL_LINEAR`, `GL_LINEAR_MIPMAP_LINEAR`...
    /// @param larger `GL_NEAREST` or `GL_LINEAR`
    public void setFilters(GL4 gl, int smaller, int larger)
    {
        activate(gl, 0);
        gl.glTexParameteri(target, GL4.GL_TEXTURE_MIN_FILTER, smaller);
        gl.glTexParameteri(target, GL4.GL_TEXTURE_MAG_FILTER, larger);
    }

    /// @param border `GL_REPEAT`, `GL_CLAMP_TO_EDGE`... in all the directions
    public void setBorder(GL4 gl, int border)
    {
        setBorder(gl, border, border, border);
    }

    public void setBorder(GL4 gl, int borderS, int borderT, int borderR)
    {
        activate(gl, 0);
        gl.glTexParameteri(target, GL4.GL_TEXTURE_WRAP_S, borderS);
        gl.glTexParameteri(target, GL4.GL_TEXTURE_WRAP_T, borderT);
        gl.glTexParameteri(target, GL4.GL_TEXTURE_WRAP_R, borderR);
    }

    /// Nothing if the card does not have it
    public void setAnisotropy(GL4 gl, float largest)
    {
        if ( !gl.isExtensionAvailable("GL_EXT_texture_filter_anisotropic") ) {
            return;
        }
        final float[] offered = { 1.0f };
        gl.glGetFloatv(GL4.GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, offered, 0);
        activate(gl, 0);
        gl.glTexParameterf(target, GL4.GL_TEXTURE_MAX_ANISOTROPY_EXT, largest < offered[0] ? largest : offered[0]);
    }

    /**
    Which channel of the texture the programs read in each one of theirs.
    @param red `GL_RED`, `GL_GREEN`, `GL_BLUE`, `GL_ALPHA`, `GL_ZERO` or `GL_ONE`
    */
    public void setSwizzle(GL4 gl, int red, int green, int blue, int alpha)
    {
        final int[] channels = { red, green, blue, alpha };
        activate(gl, 0);
        gl.glTexParameteriv(target, GL4.GL_TEXTURE_SWIZZLE_RGBA, channels, 0);
    }

    /// The graphics card makes the smaller levels from the first one
    public void makeLevels(GL4 gl)
    {
        activate(gl, 0);
        gl.glGenerateMipmap(target);
    }
}
