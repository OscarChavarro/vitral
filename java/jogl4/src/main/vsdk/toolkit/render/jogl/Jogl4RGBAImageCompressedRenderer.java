package vsdk.toolkit.render.jogl;

import java.util.Collections;
import java.util.IdentityHashMap;
import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.media.image.ImageOperations;
import vsdk.toolkit.media.image.MipmapSizes;
import vsdk.toolkit.media.image.RGBAImageCompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class Jogl4RGBAImageCompressedRenderer extends Jogl4Renderer {
    private static final IdentityHashMap<RGBAImageCompressed, Integer> COMPILED_IMAGES =
        new IdentityHashMap<>();

    public static int activate(GL4 gl, RGBAImageCompressed img)
    {
        return activate(gl, img, 0);
    }

    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @return the identifier of the texture, made the first time that the image
    is activated, or -1 if it can not be made
    */
    public static int activate(GL4 gl, RGBAImageCompressed img, int unit)
    {
        return img == null ? -1 : activate(gl, Collections.singletonList(img), unit);
    }

    /**
    The same, for a texture that has the given levels: without them, the
    graphics card makes the ones of its mipmap.
    @param levels from the image to its smallest version, as
    `ImagePersistenceDds.importLevels` gives them; the first one is the key
    for the other operations. They are used only the first time
    */
    public static int activate(GL4 gl, List<RGBAImageCompressed> levels, int unit)
    {
        if ( levels.isEmpty() || levels.get(0) == null ) {
            return -1;
        }

        RGBAImageCompressed img = levels.get(0);
        Integer textureId = COMPILED_IMAGES.get(img);
        if ( textureId == null ) {
            textureId = upload(gl, levels);
            if ( textureId <= 0 ) {
                return -1;
            }
            COMPILED_IMAGES.put(img, textureId);
        }

        gl.glActiveTexture(GL4.GL_TEXTURE0 + unit);
        gl.glBindTexture(GL4.GL_TEXTURE_2D, textureId);
        return textureId;
    }

    public static void deactivate(GL4 gl, RGBAImageCompressed img)
    {
        if ( img != null && COMPILED_IMAGES.containsKey(img) ) {
            gl.glBindTexture(GL4.GL_TEXTURE_2D, 0);
        }
    }

    static void unloadAll(GL4 gl)
    {
        for ( Integer textureId : COMPILED_IMAGES.values() ) {
            int[] tmp = new int[] { textureId };
            gl.glDeleteTextures(1, tmp, 0);
        }
        COMPILED_IMAGES.clear();
    }

    public static void unload(GL4 gl, RGBAImageCompressed img)
    {
        Integer textureId = COMPILED_IMAGES.remove(img);
        if ( textureId == null ) {
            return;
        }

        int[] tmp = new int[] { textureId };
        gl.glDeleteTextures(1, tmp, 0);
    }

    public static void draw(GL4 gl, RGBAImageCompressed img)
    {
        int textureId = activate(gl, img);
        if ( textureId <= 0 ) {
            return;
        }

        gl.glDisable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);
        gl.glEnable(GL4.GL_BLEND);
        gl.glBlendFunc(GL4.GL_SRC_ALPHA, GL4.GL_ONE_MINUS_SRC_ALPHA);

        Jogl4ImageRenderer.drawLowerLeftOverlay(gl, textureId, img.getXSize(), img.getYSize());

        gl.glDisable(GL4.GL_BLEND);
        gl.glEnable(GL4.GL_DEPTH_TEST);
    }

    /// A mipmap of a single level is completed by the graphics card
    /// OWN (return): new object, or null if it can not be made; the caller disposes it.
    private static Jogl4Texture createCompressed(GL4 gl, List<RGBAImageCompressed> levels)
    {
        if ( levels.size() > 1 ) {
            return Jogl4ImageUploader.createTexture(gl, levels);
        }
        final RGBAImageCompressed image = levels.get(0);
        final int format = Jogl4ImageUploader.findCompressedFormat(image.getCompressionFormat());
        if ( format == 0 ) {
            return null;
        }
        /// OWN: returned to the caller.
        Jogl4Texture texture = new Jogl4Texture(gl, GL4.GL_TEXTURE_2D, format, image.getXSize(), image.getYSize(), 1,
            MipmapSizes.computeLevelCount(image.getXSize(), image.getYSize()));
        Jogl4ImageUploader.write(gl, levels, 0, texture);
        texture.makeLevels(gl);
        return texture;
    }

    /// OWN (return): new object, or null if it can not be made; the caller disposes it.
    private static Jogl4Texture createDecompressed(GL4 gl, List<RGBAImageCompressed> levels)
    {
        // S3TC not available (e.g. macOS Core Profile): decode in CPU
        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "Jogl4RGBAImageCompressedRenderer.upload",
            "S3TC extension not available; decoding compressed texture in CPU.");
        /// OWN: returned to the caller.
        Jogl4Texture texture = null;
        for ( int i = 0; i < levels.size(); i++ ) {
            final RGBAImageUncompressed image = ImageOperations.decompress(levels.get(i));
            if ( image.getRawImageDirectBuffer() == null ) {
                if ( texture != null ) {
                    texture.dispose(gl);
                }
                return null;
            }
            if ( levels.size() == 1 ) {
                texture = Jogl4ImageUploader.createTexture(gl, image, Jogl4ImageUploader.Mipmaps.HARDWARE);
            }
            else {
                if ( texture == null ) {
                    texture = new Jogl4Texture(gl, GL4.GL_TEXTURE_2D, GL4.GL_RGBA8, image.getXSize(),
                        image.getYSize(), 1, levels.size());
                }
                texture.write(gl, i, 0, GL4.GL_RGBA, GL4.GL_UNSIGNED_BYTE, image.getRawImageDirectBuffer());
            }
        }
        return texture;
    }

    private static int upload(GL4 gl, List<RGBAImageCompressed> levels)
    {
        if ( levels.get(0).getCompressedDataSize() <= 0 ) {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "Jogl4RGBAImageCompressedRenderer.upload",
                "Invalid compressed texture size.");
            return 0;
        }
        Jogl4Texture texture = Jogl4ImageUploader.isCompressionSupported(gl) ? createCompressed(gl, levels) : null;
        if ( texture == null ) {
            texture = createDecompressed(gl, levels);
        }
        if ( texture == null ) {
            return 0;
        }
        texture.setFilters(gl, Jogl4ImageRenderer.minFilterParam(), Jogl4ImageRenderer.magFilterParam());
        texture.deactivate(gl, 0);
        return texture.detach();
    }
}
