package vsdk.toolkit.render.jogl;

// Java classes
import java.util.IdentityHashMap;
import java.util.Map;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.media.RGBColorPalette;
import vsdk.toolkit.media.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureLump;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomTextureLumpPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;

/**
The JOGL 4 member of the family of the `DoomTextureLumpRenderer`s (`Jogl4DoomTextureLumpRenderer`,
`Jogl2DoomTextureLumpRenderer`, `WebGLDoomTextureLumpRenderer`, `OpenGL4DoomTextureLumpRenderer`,
`OpenGL1DoomTextureLumpRenderer`); Java port of `WebGLDoomTextureLumpRenderer` (TypeScript).

Draws a `DoomTextureLump` over a viewport, as a HUD, where `DoomTextureLumpPainter` places it: its picture at its own
size (a texel is a pixel) in the upper right corner with its labels, when it is animated its animation playing under
it, and the same picture enlarged by a whole factor in the room at the left of them. The texels are drawn as squares,
without interpolation, in the colors of a palette, black where they are transparent. The viewport starts at the lower
left corner of the surface.
*/
public class Jogl4DoomTextureLumpRenderer
{
    private final Jogl4Gizmo2DDrawListRenderer frameRenderer;
    private final Gizmo2DDrawList list;
    /// The texture and the palette of the images kept, and the RGB image of each of its frames
    private DoomTextureLump texture;
    private RGBColorPalette palette;
    private final Map<DoomPicture, RGBImageUncompressed> images;

    /**
    @param provider rasterizer of the labels
    */
    public Jogl4DoomTextureLumpRenderer(LabelImageProvider provider)
    {
        frameRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
        texture = null;
        palette = null;
        images = new IdentityHashMap<DoomPicture, RGBImageUncompressed>();
    }

    /**
    PRE: the OpenGL 4 viewport is the given one.
    @param gl OpenGL context
    @param inTexture the texture to draw
    @param inPalette the colors of its texels
    @param tic the tic of its animation, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, DoomTextureLump inTexture, RGBColorPalette inPalette, long tic, int viewportWidth,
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

    private void drawPicture(GL4 gl, DoomPicture picture, int[] rectangle, int viewportWidth, int viewportHeight)
    {
        final RGBImageUncompressed image = imageOf(picture);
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

    private void releaseImages(GL4 gl)
    {
        for ( RGBImageUncompressed image : images.values() ) {
            Jogl4ImageRenderer.unload(gl, image);
        }
        images.clear();
        texture = null;
        palette = null;
    }

    /**
    Releases the images of the texture and of the labels. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL4 gl)
    {
        releaseImages(gl);
        frameRenderer.disposeGlResources(gl);
    }
}
