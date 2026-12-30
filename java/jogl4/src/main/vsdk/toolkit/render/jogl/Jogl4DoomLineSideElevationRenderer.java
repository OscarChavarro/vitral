package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevation;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomLineSideElevationPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;

/**
The JOGL 4 member of the family of the `DoomLineSideElevationRenderer`s (`Jogl4DoomLineSideElevationRenderer`,
`Jogl2DoomLineSideElevationRenderer`, `WebGLDoomLineSideElevationRenderer`, `OpenGL4DoomLineSideElevationRenderer`,
`OpenGL1DoomLineSideElevationRenderer`).

Draws a `DoomLineSideElevation` over a viewport, as a HUD: the wall of an
oriented edge of a map of the Doom engine seen from the front, where
`DoomLineSideElevationPainter` places it, with the images of the renderer of
the map (`Jogl4DoomImageRenderer`) at a tic of their animations. The texels
are drawn as squares, without interpolation. The viewport starts at the lower
left corner of the surface.
*/
public class Jogl4DoomLineSideElevationRenderer
{
    private final Jogl4Gizmo2DDrawListRenderer backgroundRenderer;
    private final Jogl4Gizmo2DDrawListRenderer frameRenderer;
    private final Gizmo2DDrawList list;

    /**
    @param provider rasterizer of the name of the edge
    */
    public Jogl4DoomLineSideElevationRenderer(LabelImageProvider provider)
    {
        backgroundRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        frameRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
    }

    /**
    PRE: the OpenGL 4 viewport is the given one.
    @param gl OpenGL context
    @param elevation the wall of the edge
    @param images the images of the map of the edge
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, DoomLineSideElevation elevation, Jogl4DoomImageRenderer images, int tic,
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

    private static void drawParts(GL4 gl, DoomLineSideElevation elevation, Jogl4DoomImageRenderer images, int tic,
                                  int viewportWidth, int viewportHeight)
    {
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
        for ( int i = 0; i < elevation.getParts().size(); i++ ) {
            final DoomLineSideElevationPart part = elevation.getParts().get(i);
            final RGBImageUncompressed image =
                images.activate(gl, images.frameAt(images.indexOf(part.getImage(), false), tic));
            final int texture = image == null ? -1 : Jogl4ImageRenderer.activate(gl, image);
            if ( texture <= 0 ) {
                continue;
            }
            final double[] r =
                DoomLineSideElevationPainter.calculateRectangle(elevation, part, viewportWidth, viewportHeight);
            final double[] t = DoomLineSideElevationPainter.calculateTextureCoordinates(part, image.getXSize(),
                image.getYSize(), tic);
            final float x0 = (float)r[0];
            final float y0 = (float)r[1];
            final float x1 = (float)r[2];
            final float y1 = (float)r[3];
            final float u0 = (float)t[0];
            final float v0 = (float)t[1];
            final float u1 = (float)t[2];
            final float v1 = (float)t[3];
            final float[] positions = {
                x0, y1, 0,  x1, y1, 0,  x1, y0, 0,
                x0, y1, 0,  x1, y0, 0,  x0, y0, 0
            };
            final float[] uvCoordinates = {
                u0, v1,  u1, v1,  u1, v0,
                u0, v1,  u1, v0,  u0, v0
            };
            // The renderers of the map share the texture, and keep their own filter
            final int[] filter = new int[1];
            gl.glGetTexParameteriv(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MAG_FILTER, filter, 0);
            gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MAG_FILTER, GL4.GL_NEAREST);
            Jogl4ImageRenderer.drawTexturedQuad(gl, texture, toClip, positions, uvCoordinates, 1.0f, 1.0f, 1.0f);
            Jogl4ImageRenderer.activate(gl, image);
            gl.glTexParameteri(GL4.GL_TEXTURE_2D, GL4.GL_TEXTURE_MAG_FILTER, filter[0]);
            Jogl4ImageRenderer.deactivate(gl, image);
        }
        if ( cullFaceWasEnabled ) {
            gl.glEnable(GL4.GL_CULL_FACE);
        }
        if ( depthTestWasEnabled ) {
            gl.glEnable(GL4.GL_DEPTH_TEST);
        }
    }

    /**
    Releases the images of the names. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL4 gl)
    {
        backgroundRenderer.disposeGlResources(gl);
        frameRenderer.disposeGlResources(gl);
    }
}
