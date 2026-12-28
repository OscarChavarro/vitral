package vsdk.toolkit.render.jogl;

import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.environment.background.CubeMapBackground;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.ImageOperations;
import vsdk.toolkit.media.image.MipmapSizes;
import vsdk.toolkit.media.image.RGBAImageCompressed;

/**
Makes the textures of the images in memory, with the levels of their mipmaps:
the ones that their file has (`ImagePersistenceDds.importLevels`), the ones
that the graphics card makes, or the ones made here, which are the same with
every driver. The image is not needed once it is in a texture.

A gray image has a texture of one channel (`GL_R8`), and one of gray and alpha
has two (`GL_RG8`): the programs read the gray as red, green and blue.

By default, the bottom row of an image is the one of the coordinate 0, as in
OpenGL.
*/
public final class Jogl4ImageUploader
{
    /// Where the smaller levels of a texture come from
    public enum Mipmaps {
        /// There is only the image itself
        NONE,
        /// The graphics card makes them
        HARDWARE,
        /// Means of four pixels, rounded down (`ImageOperations.halve`)
        ROUNDED_DOWN,
        /// Means of four pixels, rounded to the nearest
        ROUNDED_NEAREST
    }

    private Jogl4ImageUploader()
    {
    }

    private static int findDataFormat(int bytesPerPixel)
    {
        final int[] formats = { GL4.GL_RED, GL4.GL_RG, GL4.GL_RGB, GL4.GL_RGBA };
        return formats[bytesPerPixel - 1];
    }

    /// @return `GL_R8`, `GL_RG8`, `GL_RGB8` or `GL_RGBA8`
    public static int findFormat(int bytesPerPixel)
    {
        final int[] formats = { GL4.GL_R8, GL4.GL_RG8, GL4.GL_RGB8, GL4.GL_RGBA8 };
        return formats[bytesPerPixel - 1];
    }

    /**
    @param compressionFormat `RGBAImageCompressed.COMPRESSION_DXT1`...
    @return `GL_COMPRESSED_RGBA_S3TC_DXT1_EXT`..., or 0 for an unknown one
    */
    public static int findCompressedFormat(int compressionFormat)
    {
        switch ( compressionFormat ) {
          case RGBAImageCompressed.COMPRESSION_DXT1:
            return GL4.GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
          case RGBAImageCompressed.COMPRESSION_DXT3:
            return GL4.GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
          case RGBAImageCompressed.COMPRESSION_DXT5:
            return GL4.GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
          default:
            return 0;
        }
    }

    /// @return true if the current context has textures compressed with DXT1, DXT3 and DXT5
    public static boolean isCompressionSupported(GL4 gl)
    {
        return gl.isExtensionAvailable("GL_EXT_texture_compression_s3tc") ||
            gl.isExtensionAvailable("GL_ANGLE_texture_compression_dxt1") ||
            gl.isExtensionAvailable("GL_ANGLE_texture_compression_dxt3") ||
            gl.isExtensionAvailable("GL_ANGLE_texture_compression_dxt5");
    }

    /**
    The memory for images of that size and that kind of pixels and, unless
    there are no mipmaps, for all their smaller levels.
    @param target `GL_TEXTURE_2D`, `GL_TEXTURE_RECTANGLE` or `GL_TEXTURE_CUBE_MAP`
    @param bytesPerPixel of `Image.getBytesPerPixel`
    */
    /// OWN (return): new object; the caller disposes it while its context is current.
    public static Jogl4Texture createTexture(GL4 gl, int target, int width, int height, int bytesPerPixel,
        Mipmaps mipmaps)
    {
        final int levelCount = mipmaps == Mipmaps.NONE ? 1 : MipmapSizes.computeLevelCount(width, height);
        /// OWN: returned to the caller.
        Jogl4Texture texture = new Jogl4Texture(gl, target, findFormat(bytesPerPixel), width, height, 1, levelCount);
        if ( bytesPerPixel == 1 ) {
            texture.setSwizzle(gl, GL4.GL_RED, GL4.GL_RED, GL4.GL_RED, GL4.GL_ONE);
        }
        else if ( bytesPerPixel == 2 ) {
            texture.setSwizzle(gl, GL4.GL_RED, GL4.GL_RED, GL4.GL_RED, GL4.GL_GREEN);
        }
        return texture;
    }

    /// The bottom row of the image is the one of the coordinate 0
    /// BORROW: `imageRef`, `textureRef`: valid during the call.
    public static void write(GL4 gl, Image imageRef, int layer, Mipmaps mipmaps, Jogl4Texture textureRef)
    {
        write(gl, imageRef, layer, mipmaps, textureRef, false);
    }

    /**
    An image and as many smaller levels as the texture has. With
    `Mipmaps.HARDWARE`, the levels of all the layers are made each time.
    @param imageRef with an array of bytes, of the size of the texture
    @param layer slice, picture of the array or side of the cube; 0 for two dimensions
    @param fromTop true if the top row is the one of the coordinate 0, as in Direct3D
    */
    /// BORROW: `imageRef`, `textureRef`: valid during the call.
    public static void write(GL4 gl, Image imageRef, int layer, Mipmaps mipmaps, Jogl4Texture textureRef,
        boolean fromTop)
    {
        final int dataFormat = findDataFormat(imageRef.getBytesPerPixel());
        Image source = imageRef.isRawImageFromTop() == fromTop ? imageRef : ImageOperations.createReversed(imageRef);
        final boolean here = mipmaps == Mipmaps.ROUNDED_DOWN || mipmaps == Mipmaps.ROUNDED_NEAREST;
        final int levelCount = here ? textureRef.getLevelCount() : 1;
        for ( int level = 0; level < levelCount; level++ ) {
            textureRef.write(gl, level, layer, dataFormat, GL4.GL_UNSIGNED_BYTE, source.getRawImageDirectBuffer());
            if ( level + 1 < levelCount ) {
                source = ImageOperations.halve(source, mipmaps == Mipmaps.ROUNDED_DOWN ?
                    ImageOperations.Rounding.DOWN : ImageOperations.Rounding.NEAREST);
            }
        }
        if ( mipmaps == Mipmaps.HARDWARE ) {
            textureRef.makeLevels(gl);
        }
    }

    /// The bottom row of the image is the one of the coordinate 0
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object, or null if the image is empty or has no array of bytes; the caller
    /// disposes it while its context is current.
    public static Jogl4Texture createTexture(GL4 gl, Image imageRef, Mipmaps mipmaps)
    {
        return createTexture(gl, imageRef, mipmaps, false);
    }

    /**
    A texture of two dimensions, which repeats at its borders and filters
    between its pixels and its levels.
    @param imageRef with an array of bytes
    @param fromTop true if the top row is the one of the coordinate 0, as in Direct3D
    */
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object, or null if the image is empty or has no array of bytes; the caller
    /// disposes it while its context is current.
    public static Jogl4Texture createTexture(GL4 gl, Image imageRef, Mipmaps mipmaps, boolean fromTop)
    {
        if ( imageRef.getRawImageDirectBuffer() == null || imageRef.getBytesPerPixel() < 1 ||
             imageRef.getXSize() < 1 || imageRef.getYSize() < 1 ) {
            return null;
        }
        /// OWN: returned to the caller.
        Jogl4Texture texture = createTexture(gl, GL4.GL_TEXTURE_2D, imageRef.getXSize(), imageRef.getYSize(),
            imageRef.getBytesPerPixel(), mipmaps);
        write(gl, imageRef, 0, mipmaps, texture, fromTop);
        return texture;
    }

    /**
    A cube map which filters through the edges between its sides (it turns on
    `GL_TEXTURE_CUBE_MAP_SEAMLESS` for the whole context).
    @param sidesRef six square images of the same size and kind: +X, -X, +Y, -Y, +Z, -Z
    */
    /// BORROW: `sidesRef`: six images; valid during the call.
    /// OWN (return): new object, or null if they are not such images; the caller disposes it while
    /// its context is current.
    public static Jogl4Texture createCubeMap(GL4 gl, Image[] sidesRef, Mipmaps mipmaps)
    {
        final int size = sidesRef[0].getXSize();
        final int bytesPerPixel = sidesRef[0].getBytesPerPixel();
        for ( int i = 0; i < Jogl4Texture.CUBE_SIDE_COUNT; i++ ) {
            final Image side = sidesRef[i];
            if ( side.getXSize() != size || side.getYSize() != size || side.getBytesPerPixel() != bytesPerPixel ||
                 bytesPerPixel < 1 || size < 1 || side.getRawImageDirectBuffer() == null ) {
                return null;
            }
        }
        /// OWN: returned to the caller.
        Jogl4Texture texture = createTexture(gl, GL4.GL_TEXTURE_CUBE_MAP, size, size, bytesPerPixel, mipmaps);
        for ( int i = 0; i < Jogl4Texture.CUBE_SIDE_COUNT; i++ ) {
            // The graphics card makes the levels when all the sides are there
            write(gl, sidesRef[i], i, mipmaps == Mipmaps.HARDWARE ? Mipmaps.NONE : mipmaps, texture);
        }
        if ( mipmaps == Mipmaps.HARDWARE ) {
            texture.makeLevels(gl);
        }
        texture.setBorder(gl, GL4.GL_CLAMP_TO_EDGE);
        gl.glEnable(GL4.GL_TEXTURE_CUBE_MAP_SEAMLESS);
        return texture;
    }

    /**
    The cube map of a background, in the axes of OpenGL, with y up: a program
    reads what is in the direction (x, y, z) of the background at (x, z, -y)
    (`CubeMapBackground.createCubeMapFace`).
    */
    /// BORROW: `backgroundRef`: valid during the call.
    /// OWN (return): new object, or null if its images are not six square ones of the same size;
    /// the caller disposes it while its context is current.
    public static Jogl4Texture createCubeMap(GL4 gl, CubeMapBackground backgroundRef, Mipmaps mipmaps)
    {
        final int[] places = { CubeMapBackground.RIGHT, CubeMapBackground.LEFT,
            CubeMapBackground.UP, CubeMapBackground.DOWN, CubeMapBackground.BACK, CubeMapBackground.FRONT };
        final Image[] faces = new Image[Jogl4Texture.CUBE_SIDE_COUNT];
        for ( int i = 0; i < Jogl4Texture.CUBE_SIDE_COUNT; i++ ) {
            faces[i] = backgroundRef.createCubeMapFace(places[i]);
            if ( faces[i] == null ) {
                return null;
            }
        }
        return createCubeMap(gl, faces, mipmaps);
    }

    /**
    The levels of a compressed image in one layer of a texture of its format.
    Those that the texture does not have are not used.
    */
    /// BORROW: `levelsRef`, `textureRef`: valid during the call.
    public static void write(GL4 gl, List<RGBAImageCompressed> levelsRef, int layer, Jogl4Texture textureRef)
    {
        for ( int i = 0; i < levelsRef.size() && i < textureRef.getLevelCount(); i++ ) {
            final RGBAImageCompressed level = levelsRef.get(i);
            textureRef.writeCompressed(gl, i, layer, level.getCompressedDataSize(), level.getRawImageDirectBuffer());
        }
    }

    /**
    A texture of two dimensions which stays compressed. The first row of its
    data is the one of the coordinate 0.
    @param levelsRef from the largest one to the smallest one; only the first one for a texture without
    mipmaps
    */
    /// BORROW: `levelsRef`: valid during the call.
    /// OWN (return): new object, or null if there are no levels, or the graphics card does not have
    /// their format; the caller disposes it while its context is current.
    public static Jogl4Texture createTexture(GL4 gl, List<RGBAImageCompressed> levelsRef)
    {
        if ( levelsRef.isEmpty() || !isCompressionSupported(gl) ) {
            return null;
        }
        final RGBAImageCompressed first = levelsRef.get(0);
        final int format = findCompressedFormat(first.getCompressionFormat());
        if ( format == 0 ) {
            return null;
        }
        /// OWN: returned to the caller.
        Jogl4Texture texture = new Jogl4Texture(
            gl, GL4.GL_TEXTURE_2D, format, first.getXSize(), first.getYSize(), 1, levelsRef.size());
        write(gl, levelsRef, 0, texture);
        return texture;
    }
}
