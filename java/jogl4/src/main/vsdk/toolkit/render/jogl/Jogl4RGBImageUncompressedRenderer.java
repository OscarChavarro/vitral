package vsdk.toolkit.render.jogl;

import java.util.IdentityHashMap;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.media.image.RGBImageUncompressed;

public class Jogl4RGBImageUncompressedRenderer extends Jogl4Renderer {
    private static final IdentityHashMap<RGBImageUncompressed, Integer> COMPILED_IMAGES =
        new IdentityHashMap<>();

    public static int activate(GL4 gl, RGBImageUncompressed img)
    {
        if ( img == null ) {
            return -1;
        }

        Integer textureId = COMPILED_IMAGES.get(img);
        if ( textureId == null ) {
            textureId = upload(gl, img);
            COMPILED_IMAGES.put(img, textureId);
        }

        gl.glActiveTexture(GL4.GL_TEXTURE0);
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

    private static int upload(GL4 gl, RGBImageUncompressed img)
    {
        int[] tmp = new int[1];
        gl.glGenTextures(1, tmp, 0);
        int textureId = tmp[0];

        gl.glActiveTexture(GL4.GL_TEXTURE0);
        gl.glBindTexture(GL4.GL_TEXTURE_2D, textureId);

        gl.glPixelStorei(GL4.GL_UNPACK_ALIGNMENT, 1);
        gl.glTexImage2D(
            GL4.GL_TEXTURE_2D,
            0,
            img instanceof vsdk.toolkit.media.image.NormalMapTexture ? GL4.GL_RGB32F : GL4.GL_RGB8,
            img.getXSize(),
            img.getYSize(),
            0,
            GL4.GL_RGB,
            img instanceof vsdk.toolkit.media.image.NormalMapTexture ? GL4.GL_FLOAT : GL4.GL_UNSIGNED_BYTE,
            img instanceof vsdk.toolkit.media.image.NormalMapTexture normalTexture
                ? normalTexture.getFloatSamples() : img.getRawImageDirectBuffer());
        gl.glGenerateMipmap(GL4.GL_TEXTURE_2D);

        gl.glTexParameteri(
            GL4.GL_TEXTURE_2D,
            GL4.GL_TEXTURE_MAG_FILTER,
            Jogl4ImageRenderer.magFilterParam());
        gl.glTexParameteri(
            GL4.GL_TEXTURE_2D,
            GL4.GL_TEXTURE_MIN_FILTER,
            Jogl4ImageRenderer.minFilterParam());
        gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_WRAP_S, GL4.GL_REPEAT);
        gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_WRAP_T, GL4.GL_REPEAT);

        gl.glBindTexture(GL4.GL_TEXTURE_2D, 0);

        return textureId;
    }
}
