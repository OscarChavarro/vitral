package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevation;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomLineSideElevationPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.doom.Jogl2DoomImageRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomLineSideElevationRenderer`s
(`Jogl4DoomLineSideElevationRenderer`, `Jogl2DoomLineSideElevationRenderer`, `WebGLDoomLineSideElevationRenderer`,
`OpenGL4DoomLineSideElevationRenderer`, `OpenGL1DoomLineSideElevationRenderer`).

Draws a `DoomLineSideElevation` over a viewport, as a HUD: the wall of an
oriented edge of a map of the Doom engine seen from the front, where
`DoomLineSideElevationPainter` places it, with the images of the map
(`Jogl2DoomImageRenderer`) at a tic of their animations. The texels
are drawn as squares, without interpolation. The viewport starts at the lower
left corner of the surface.
*/
public class Jogl2DoomLineSideElevationRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer backgroundRenderer;
    private final Jogl2Gizmo2DDrawListRenderer frameRenderer;
    private final Gizmo2DDrawList list;

    /**
    @param provider rasterizer of the name of the edge
    */
    public Jogl2DoomLineSideElevationRenderer(LabelImageProvider provider)
    {
        backgroundRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        frameRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
    }

    /**
    PRE: the OpenGL 2 viewport is the given one.
    @param gl OpenGL context
    @param elevation the wall of the edge
    @param images the images of the map of the edge
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL2 gl, DoomLineSideElevation elevation, Jogl2DoomImageRenderer images, int tic,
                     int viewportWidth, int viewportHeight)
    {
        list.clear();
        DoomLineSideElevationPainter.paintBackground(list, elevation, viewportWidth, viewportHeight);
        backgroundRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
        drawParts(gl, elevation, images, tic, viewportWidth, viewportHeight);
        list.clear();
        DoomLineSideElevationPainter.paintFrame(list, elevation, viewportWidth, viewportHeight,
            frameRenderer.getLabelImageCache());
        frameRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    private static void drawParts(GL2 gl, DoomLineSideElevation elevation, Jogl2DoomImageRenderer images, int tic,
                                  int viewportWidth, int viewportHeight)
    {
        gl.glPushAttrib(GL2.GL_ENABLE_BIT | GL2.GL_COLOR_BUFFER_BIT | GL2.GL_CURRENT_BIT | GL2.GL_POLYGON_BIT |
            GL2.GL_TEXTURE_BIT);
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

        for ( int i = 0; i < elevation.getParts().size(); i++ ) {
            final DoomLineSideElevationPart part = elevation.getParts().get(i);
            final RGBImageUncompressed image =
                images.activate(gl, images.frameAt(images.indexOf(part.getImage(), false), tic));
            if ( image == null || Jogl2ImageRenderer.activate(gl, image) <= 0 ) {
                continue;
            }
            final double[] r =
                DoomLineSideElevationPainter.calculateRectangle(elevation, part, viewportWidth, viewportHeight);
            final double[] t = DoomLineSideElevationPainter.calculateTextureCoordinates(part, image.getXSize(),
                image.getYSize(), tic);
            // The renderers of the map share the texture, and keep their own filter
            final int[] filter = new int[1];
            gl.glGetTexParameteriv(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, filter, 0);
            gl.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, GL.GL_NEAREST);
            gl.glEnable(GL.GL_TEXTURE_2D);
            gl.glBegin(GL2.GL_QUADS);
            gl.glTexCoord2d(t[0], t[3]);
            gl.glVertex2d(r[0], r[3]);
            gl.glTexCoord2d(t[2], t[3]);
            gl.glVertex2d(r[2], r[3]);
            gl.glTexCoord2d(t[2], t[1]);
            gl.glVertex2d(r[2], r[1]);
            gl.glTexCoord2d(t[0], t[1]);
            gl.glVertex2d(r[0], r[1]);
            gl.glEnd();
            gl.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, filter[0]);
            Jogl2ImageRenderer.deactivate(gl, image);
        }

        gl.glMatrixMode(GL2.GL_TEXTURE);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPopMatrix();
        gl.glPopAttrib();
    }

    /**
    Releases the images of the names. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        backgroundRenderer.disposeGlResources(gl);
        frameRenderer.disposeGlResources(gl);
    }
}
