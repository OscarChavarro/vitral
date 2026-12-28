package vsdk.toolkit.render.jogl;

import java.util.IdentityHashMap;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.media.image.MipmapSizes;
import vsdk.toolkit.media.image.NormalMapTexture;
import vsdk.toolkit.media.image.RGBImageUncompressed;

public class Jogl4RGBImageUncompressedRenderer extends Jogl4Renderer {
    private static final IdentityHashMap<RGBImageUncompressed, Integer> COMPILED_IMAGES =
        new IdentityHashMap<>();

    public static int activate(GL4 gl, RGBImageUncompressed img)
    {
        return activate(gl, img, 0);
    }

    public static int activate(GL4 gl, RGBImageUncompressed img, int unit)
    {
        return activate(gl, img, unit, Jogl4ImageUploader.Mipmaps.HARDWARE);
    }

    /**
    @param unit the one from which the programs read the texture; it is left
    as the active one
    @param mipmaps where the smaller levels come from when the texture is made
    @return the identifier of the texture, made the first time that the image
    is activated, or -1 if it can not be made
    */
    public static int activate(GL4 gl, RGBImageUncompressed img, int unit, Jogl4ImageUploader.Mipmaps mipmaps)
    {
        if ( img == null ) {
            return -1;
        }

        Integer textureId = COMPILED_IMAGES.get(img);
        if ( textureId == null ) {
            textureId = upload(gl, img, mipmaps);
            if ( textureId <= 0 ) {
                return -1;
            }
            COMPILED_IMAGES.put(img, textureId);
        }

        gl.glActiveTexture(GL4.GL_TEXTURE0 + unit);
        gl.glBindTexture(GL4.GL_TEXTURE_2D, textureId);
        return textureId;
    }

    public static void deactivate(GL4 gl, RGBImageUncompressed img)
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

    public static void unload(GL4 gl, RGBImageUncompressed img)
    {
        Integer textureId = COMPILED_IMAGES.remove(img);
        if ( textureId == null ) {
            return;
        }

        int[] tmp = new int[] { textureId };
        gl.glDeleteTextures(1, tmp, 0);
    }

    public static void draw(GL4 gl, RGBImageUncompressed img)
    {
        int textureId = activate(gl, img);
        if ( textureId <= 0 ) {
            return;
        }

        gl.glDisable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);

        Jogl4ImageRenderer.drawLowerLeftOverlay(gl, textureId, img.getXSize(), img.getYSize());

        gl.glEnable(GL4.GL_DEPTH_TEST);
    }

    private static int upload(GL4 gl, RGBImageUncompressed img, Jogl4ImageUploader.Mipmaps mipmaps)
    {
        Jogl4Texture texture = null;
        if ( img instanceof NormalMapTexture normalTexture ) {
            if ( img.getXSize() > 0 && img.getYSize() > 0 ) {
                texture = new Jogl4Texture(gl, GL4.GL_TEXTURE_2D, GL4.GL_RGB32F, img.getXSize(), img.getYSize(), 1,
                    MipmapSizes.computeLevelCount(img.getXSize(), img.getYSize()));
                texture.write(gl, 0, 0, GL4.GL_RGB, GL4.GL_FLOAT, normalTexture.getFloatSamples());
                texture.makeLevels(gl);
            }
        }
        else {
            texture = Jogl4ImageUploader.createTexture(gl, img, mipmaps);
        }
        if ( texture == null ) {
            Logger.reportMessage(null, VSDK.ERROR, "Jogl4RGBImageUncompressedRenderer.upload",
                "RGBImageUncompressed has no raw image data");
            return 0;
        }
        texture.setFilters(gl, Jogl4ImageRenderer.minFilterParam(), Jogl4ImageRenderer.magFilterParam());
        texture.setBorder(gl, GL4.GL_CLAMP_TO_EDGE);
        texture.deactivate(gl, 0);
        return texture.detach();
    }
}
