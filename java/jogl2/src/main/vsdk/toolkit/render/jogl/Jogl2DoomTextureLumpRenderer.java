package vsdk.toolkit.render.jogl;

// Java classes
import java.util.IdentityHashMap;
import java.util.Map;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.media.RGBColorPalette;
import vsdk.toolkit.media.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureLump;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomTextureLumpPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;

/**
The JOGL 2 member of the family of the `DoomTextureLumpRenderer`s (`Jogl4DoomTextureLumpRenderer`,
`Jogl2DoomTextureLumpRenderer`, `WebGLDoomTextureLumpRenderer`, `OpenGL4DoomTextureLumpRenderer`,
`OpenGL1DoomTextureLumpRenderer`); Java port of `WebGLDoomTextureLumpRenderer` (TypeScript).

Draws a `DoomTextureLump` over a viewport, as a HUD, where `DoomTextureLumpPainter` places it: its picture at its own
size (a texel is a pixel) in the upper right corner with its labels, when it is animated its animation playing under
it, and the same picture enlarged by a whole factor in the room at the left of them. The texels are drawn as squares,
without interpolation, in the colors of a palette, black where they are transparent. The viewport starts at the lower
left corner of the surface.
*/
public class Jogl2DoomTextureLumpRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer frameRenderer;
    private final Gizmo2DDrawList list;
    /// The texture and the palette of the images kept, and the RGB image of each of its frames
    private DoomTextureLump texture;
    private RGBColorPalette palette;
    private final Map<DoomPicture, RGBImageUncompressed> images;

    /**
    @param provider rasterizer of the labels
    */
    public Jogl2DoomTextureLumpRenderer(LabelImageProvider provider)
    {
        frameRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
        texture = null;
        palette = null;
        images = new IdentityHashMap<DoomPicture, RGBImageUncompressed>();
    }

    /**
    PRE: the OpenGL 2 viewport is the given one.
    @param gl OpenGL context
    @param inTexture the texture to draw
    @param inPalette the colors of its texels
    @param tic the tic of its animation, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL2 gl, DoomTextureLump inTexture, RGBColorPalette inPalette, long tic, int viewportWidth,
                     int viewportHeight)
    {
        if ( inTexture != texture || inPalette != palette ) {
            releaseImages(gl);
            texture = inTexture;
            palette = inPalette;
        }
        drawPicture(gl, inTexture.getPicture(), DoomTextureLumpPainter.calculateRectangle(inTexture,
            DoomTextureLumpPainter.MINI, tic, viewportWidth, viewportHeight, frameRenderer.getLabelImageCache()),
            viewportWidth, viewportHeight);
        drawPicture(gl, inTexture.getPicture(), DoomTextureLumpPainter.calculateRectangle(inTexture,
            DoomTextureLumpPainter.BIG, tic, viewportWidth, viewportHeight, frameRenderer.getLabelImageCache()),
            viewportWidth, viewportHeight);
        if ( inTexture.isAnimated() ) {
            drawPicture(gl, inTexture.getFrame(inTexture.getFrameAt(tic)), DoomTextureLumpPainter.calculateRectangle(
                inTexture, DoomTextureLumpPainter.ANIMATION, tic, viewportWidth, viewportHeight,
                frameRenderer.getLabelImageCache()), viewportWidth, viewportHeight);
        }
        list.clear();
        DoomTextureLumpPainter.paint(list, inTexture, tic, viewportWidth, viewportHeight,
            frameRenderer.getLabelImageCache());
        frameRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /**
    The RGB image of a picture of the texture, made once
    */
    private RGBImageUncompressed imageOf(DoomPicture picture)
    {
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

    private void drawPicture(GL2 gl, DoomPicture picture, int[] rectangle, int viewportWidth, int viewportHeight)
    {
        final RGBImageUncompressed image = imageOf(picture);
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

    private void releaseImages(GL2 gl)
    {
        for ( RGBImageUncompressed image : images.values() ) {
            Jogl2ImageRenderer.unload(gl, image);
        }
        images.clear();
        texture = null;
        palette = null;
    }

    /**
    Releases the images of the texture and of the labels. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        releaseImages(gl);
        frameRenderer.disposeGlResources(gl);
    }
}
