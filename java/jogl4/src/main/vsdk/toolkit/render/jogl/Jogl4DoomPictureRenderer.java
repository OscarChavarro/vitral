package vsdk.toolkit.render.jogl;

// Java classes
import java.util.IdentityHashMap;
import java.util.Map;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomPicture;

/**
The JOGL 4 member of the family of the `DoomPictureRenderer`s (`Jogl4DoomPictureRenderer`, `Jogl2DoomPictureRenderer`,
`WebGLDoomPictureRenderer`, `OpenGL4DoomPictureRenderer`, `OpenGL1DoomPictureRenderer`); Java port of
`WebGLDoomPictureRenderer` (TypeScript).

Draws pictures of the Doom engine in rectangles of a viewport, as part of a HUD: their texels are squares, without
interpolation, in the colors of a palette, black where they are transparent. It keeps the image of each picture until
another palette is used or `releaseImages` is called.
*/
public class Jogl4DoomPictureRenderer
{
    private RGBColorPalette palette;
    private final Map<DoomPicture, RGBImageUncompressed> images;

    public Jogl4DoomPictureRenderer()
    {
        palette = null;
        images = new IdentityHashMap<DoomPicture, RGBImageUncompressed>();
    }

    /**
    The RGB image of a picture, made once
    */
    private RGBImageUncompressed imageOf(GL4 gl, DoomPicture picture, RGBColorPalette inPalette)
    {
        if ( inPalette != palette ) {
            releaseImages(gl);
            palette = inPalette;
        }
        if ( picture.isEmpty() || palette == null ) {
            return null;
        }
        RGBImageUncompressed image = images.get(picture);
        if ( image == null ) {
            image = picture.exportToRgbImage(palette);
            images.put(picture, image);
        }
        return image;
    }

    /**
    PRE: the OpenGL 4 viewport is the given one.
    @param gl OpenGL context
    @param picture the picture to draw; an empty one draws nothing
    @param inPalette the colors of its texels
    @param rectangle left, top, right and bottom, in pixels from the upper left corner of the viewport
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, DoomPicture picture, RGBColorPalette inPalette, int[] rectangle, int viewportWidth,
                     int viewportHeight)
    {
        final RGBImageUncompressed image = imageOf(gl, picture, inPalette);
        final int textureId = image == null ? -1 : Jogl4ImageRenderer.activate(gl, image);
        if ( textureId <= 0 ) {
            return;
        }
        gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MAG_FILTER, GL4.GL_NEAREST);
        gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MIN_FILTER, GL4.GL_NEAREST);
        final boolean depthTestWasEnabled = gl.glIsEnabled(GL4.GL_DEPTH_TEST);
        final boolean cullFaceWasEnabled = gl.glIsEnabled(GL4.GL_CULL_FACE);
        gl.glDisable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);
        // Pixels of the viewport (from its upper left corner) to clip space
        final Matrix4x4d toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / viewportWidth)
            .withVal(0, 3, -1.0)
            .withVal(1, 1, -2.0 / viewportHeight)
            .withVal(1, 3, 1.0);
        final float x0 = rectangle[0];
        final float y0 = rectangle[1];
        final float x1 = rectangle[2];
        final float y1 = rectangle[3];
        final float[] positions = {
            x0, y1, 0,  x1, y1, 0,  x1, y0, 0,
            x0, y1, 0,  x1, y0, 0,  x0, y0, 0
        };
        final float[] uvCoordinates = {
            0, 0,  1, 0,  1, 1,
            0, 0,  1, 1,  0, 1
        };
        Jogl4ImageRenderer.drawTexturedQuad(gl, textureId, toClip, positions, uvCoordinates, 1.0f, 1.0f, 1.0f);
        Jogl4ImageRenderer.deactivate(gl, image);
        if ( cullFaceWasEnabled ) {
            gl.glEnable(GL4.GL_CULL_FACE);
        }
        if ( depthTestWasEnabled ) {
            gl.glEnable(GL4.GL_DEPTH_TEST);
        }
    }

    /**
    Releases the images of the pictures. PRE: the OpenGL context that drew them is current.
    */
    public void releaseImages(GL4 gl)
    {
        for ( RGBImageUncompressed image : images.values() ) {
            Jogl4ImageRenderer.unload(gl, image);
        }
        images.clear();
        palette = null;
    }
}
