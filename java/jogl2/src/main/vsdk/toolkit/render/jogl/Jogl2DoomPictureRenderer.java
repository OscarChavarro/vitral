package vsdk.toolkit.render.jogl;

// Java classes
import java.util.IdentityHashMap;
import java.util.Map;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomPicture;

/**
The JOGL 2 member of the family of the `DoomPictureRenderer`s (`Jogl4DoomPictureRenderer`, `Jogl2DoomPictureRenderer`,
`WebGLDoomPictureRenderer`, `OpenGL4DoomPictureRenderer`, `OpenGL1DoomPictureRenderer`); Java port of
`WebGLDoomPictureRenderer` (TypeScript).

Draws pictures of the Doom engine in rectangles of a viewport, as part of a HUD: their texels are squares, without
interpolation, in the colors of a palette, black where they are transparent. It keeps the image of each picture until
another palette is used or `releaseImages` is called.
*/
public class Jogl2DoomPictureRenderer
{
    private RGBColorPalette palette;
    private final Map<DoomPicture, RGBImageUncompressed> images;

    public Jogl2DoomPictureRenderer()
    {
        palette = null;
        images = new IdentityHashMap<DoomPicture, RGBImageUncompressed>();
    }

    /**
    The RGB image of a picture, made once
    */
    private RGBImageUncompressed imageOf(GL2 gl, DoomPicture picture, RGBColorPalette inPalette)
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
    PRE: the OpenGL 2 viewport is the given one.
    @param gl OpenGL context
    @param picture the picture to draw; an empty one draws nothing
    @param inPalette the colors of its texels
    @param rectangle left, top, right and bottom, in pixels from the upper left corner of the viewport
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL2 gl, DoomPicture picture, RGBColorPalette inPalette, int[] rectangle, int viewportWidth,
                     int viewportHeight)
    {
        final RGBImageUncompressed image = imageOf(gl, picture, inPalette);
        if ( image == null ) {
            return;
        }
        gl.glPushAttrib(GL2.GL_ENABLE_BIT | GL2.GL_COLOR_BUFFER_BIT | GL2.GL_CURRENT_BIT | GL2.GL_POLYGON_BIT |
            GL2.GL_TEXTURE_BIT);
        if ( Jogl2ImageRenderer.activate(gl, image) <= 0 ) {
            gl.glPopAttrib();
            return;
        }
        gl.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, GL.GL_NEAREST);
        gl.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MIN_FILTER, GL.GL_NEAREST);
        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_DEPTH_TEST);
        gl.glDisable(GL.GL_CULL_FACE);
        gl.glDisable(GL.GL_BLEND);
        gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2.GL_FILL);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_MODE, GL2.GL_MODULATE);
        gl.glColor4d(1.0, 1.0, 1.0, 1.0);
        gl.glMatrixMode(GL2.GL_TEXTURE);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        // Pixels of the viewport, from its upper left corner
        gl.glOrtho(0, viewportWidth, viewportHeight, 0, -1, 1);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        gl.glEnable(GL.GL_TEXTURE_2D);
        gl.glBegin(GL2.GL_QUADS);
        gl.glTexCoord2d(0.0, 0.0);
        gl.glVertex2d(rectangle[0], rectangle[3]);
        gl.glTexCoord2d(1.0, 0.0);
        gl.glVertex2d(rectangle[2], rectangle[3]);
        gl.glTexCoord2d(1.0, 1.0);
        gl.glVertex2d(rectangle[2], rectangle[1]);
        gl.glTexCoord2d(0.0, 1.0);
        gl.glVertex2d(rectangle[0], rectangle[1]);
        gl.glEnd();
        Jogl2ImageRenderer.deactivate(gl, image);
        gl.glMatrixMode(GL2.GL_TEXTURE);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPopMatrix();
        gl.glPopAttrib();
    }

    /**
    Releases the images of the pictures. PRE: the OpenGL context that drew them is current.
    */
    public void releaseImages(GL2 gl)
    {
        for ( RGBImageUncompressed image : images.values() ) {
            Jogl2ImageRenderer.unload(gl, image);
        }
        images.clear();
        palette = null;
    }
}
