package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.media.palette.RGBColorPalette;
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
    private final Jogl2DoomPictureRenderer pictureRenderer;
    /// The texture whose images are kept
    private DoomTextureLump texture;

    /**
    @param provider rasterizer of the labels
    */
    public Jogl2DoomTextureLumpRenderer(LabelImageProvider provider)
    {
        frameRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
        pictureRenderer = new Jogl2DoomPictureRenderer();
        texture = null;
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
        if ( inTexture != texture ) {
            pictureRenderer.releaseImages(gl);
            texture = inTexture;
        }
        pictureRenderer.draw(gl, inTexture.getPicture(), inPalette, DoomTextureLumpPainter.calculateRectangle(
            inTexture, DoomTextureLumpPainter.MINI, tic, viewportWidth, viewportHeight,
            frameRenderer.getLabelImageCache()), viewportWidth, viewportHeight);
        pictureRenderer.draw(gl, inTexture.getPicture(), inPalette, DoomTextureLumpPainter.calculateRectangle(
            inTexture, DoomTextureLumpPainter.BIG, tic, viewportWidth, viewportHeight,
            frameRenderer.getLabelImageCache()), viewportWidth, viewportHeight);
        if ( inTexture.isAnimated() ) {
            pictureRenderer.draw(gl, inTexture.getFrame(inTexture.getFrameAt(tic)), inPalette,
                DoomTextureLumpPainter.calculateRectangle(inTexture, DoomTextureLumpPainter.ANIMATION, tic,
                viewportWidth, viewportHeight, frameRenderer.getLabelImageCache()), viewportWidth, viewportHeight);
        }
        list.clear();
        DoomTextureLumpPainter.paint(list, inTexture, tic, viewportWidth, viewportHeight,
            frameRenderer.getLabelImageCache());
        frameRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Releases the images of the texture and of the labels. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        pictureRenderer.releaseImages(gl);
        texture = null;
        frameRenderer.disposeGlResources(gl);
    }
}
