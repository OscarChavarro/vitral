package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.font.VgaFont;
import vsdk.toolkit.render.raster.VgaTextScreenDump;

/**
Draws a `VgaTextScreenDump` over a viewport: the image that
`VgaTextScreenDump.computeImage` gives, scaled by the largest whole factor
that fits in the viewport (`getScale`), centered, and with the nearest texel,
so that each pixel of the screen of text is a square of the same size. The
image is computed again only when the screen or the font change. The state
of OpenGL it changes is restored.
*/
public class Jogl4VgaTextScreenDumpRenderer
{
    // The rows of the image go up in its texture: its first row is the lower one
    private static final float[] QUAD_UVS = {
        0, 0,  1, 0,  1, 1,
        0, 0,  1, 1,  0, 1
    };

    private VgaTextScreenDump dump;
    private VgaFont font;
    private RGBImageUncompressed image;

    /**
    @param gl OpenGL context
    @param inDump the screen of text
    @param inFont the font of its characters
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, VgaTextScreenDump inDump, VgaFont inFont,
                     int viewportStartX, int viewportStartY,
                     int viewportWidth, int viewportHeight)
    {
        if ( inDump != dump || inFont != font ) {
            disposeGlResources(gl);
            dump = inDump;
            font = inFont;
            image = dump.computeImage(font, true);
        }
        final int width = image.getXSize();
        final int height = image.getYSize();
        final int scale = VgaTextScreenDump.getScale(width, height, viewportWidth, viewportHeight);
        final int x0 = viewportStartX + VgaTextScreenDump.getOffset(width, scale, viewportWidth);
        final int y0 = viewportStartY + VgaTextScreenDump.getOffset(height, scale, viewportHeight);
        final int x1 = x0 + width * scale;
        final int y1 = y0 + height * scale;

        int[] viewport = new int[4];
        gl.glGetIntegerv(GL4.GL_VIEWPORT, viewport, 0);
        final int surfaceWidth = viewport[0] + viewport[2];
        final int surfaceHeight = viewport[1] + viewport[3];
        final boolean depthTestWasEnabled = gl.glIsEnabled(GL4.GL_DEPTH_TEST);
        final boolean cullFaceWasEnabled = gl.glIsEnabled(GL4.GL_CULL_FACE);
        gl.glViewport(0, 0, surfaceWidth, surfaceHeight);
        gl.glDisable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);

        // Pixels of the surface (from its lower left corner) to clip space
        Matrix4x4d toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / surfaceWidth)
            .withVal(0, 3, -1.0)
            .withVal(1, 1, 2.0 / surfaceHeight)
            .withVal(1, 3, -1.0);
        float[] positions = {
            x0, y0, 0,  x1, y0, 0,  x1, y1, 0,
            x0, y0, 0,  x1, y1, 0,  x0, y1, 0
        };
        Jogl4ImageRenderer.TextureFilterMode previousMode = Jogl4ImageRenderer.getTextureFilterMode();
        int texture;
        Jogl4ImageRenderer.setTextureFilterMode(Jogl4ImageRenderer.TextureFilterMode.NEAREST);
        try {
            texture = Jogl4ImageRenderer.activate(gl, image);
        }
        finally {
            Jogl4ImageRenderer.setTextureFilterMode(previousMode);
        }
        Jogl4ImageRenderer.drawTexturedQuad(gl, texture, toClip, positions, QUAD_UVS, 1.0f, 1.0f, 1.0f);

        if ( cullFaceWasEnabled ) {
            gl.glEnable(GL4.GL_CULL_FACE);
        }
        if ( depthTestWasEnabled ) {
            gl.glEnable(GL4.GL_DEPTH_TEST);
        }
        gl.glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    }

    /**
    Deletes the texture of the image.
    PRE: the OpenGL context that created it is current.
    @param gl OpenGL context
    */
    public void disposeGlResources(GL4 gl)
    {
        if ( image != null ) {
            Jogl4ImageRenderer.unload(gl, image);
        }
        dump = null;
        font = null;
        image = null;
    }
}
