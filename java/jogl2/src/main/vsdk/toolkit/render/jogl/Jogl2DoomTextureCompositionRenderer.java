package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.doom.DoomTextureComposition;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomTextureCompositionLayout;
import vsdk.toolkit.render.doom.DoomTextureCompositionPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;

/**
The JOGL 2 member of the family of the `DoomTextureCompositionRenderer`s (`Jogl4DoomTextureCompositionRenderer`,
`Jogl2DoomTextureCompositionRenderer`, `WebGLDoomTextureCompositionRenderer`, `OpenGL4DoomTextureCompositionRenderer`,
`OpenGL1DoomTextureCompositionRenderer`); Java port of `WebGLDoomTextureCompositionRenderer` (TypeScript).

Draws a `DoomTextureComposition` over a viewport, as a HUD: the wall texture and its patches taken apart, where
`DoomTextureCompositionLayout` places them, with the frames and the labels of `DoomTextureCompositionPainter`. The
viewport starts at the lower left corner of the surface.
*/
public class Jogl2DoomTextureCompositionRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer frameRenderer;
    private final Jogl2DoomPictureRenderer pictureRenderer;
    private final Gizmo2DDrawList list;
    /// The places of the last composition, kept while it and the size of the viewport are the same
    private DoomTextureComposition composition;
    private DoomTextureCompositionLayout layout;
    private int layoutWidth;
    private int layoutHeight;

    /**
    @param provider rasterizer of the labels
    */
    public Jogl2DoomTextureCompositionRenderer(LabelImageProvider provider)
    {
        frameRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        pictureRenderer = new Jogl2DoomPictureRenderer();
        list = new Gizmo2DDrawList();
        composition = null;
        layout = null;
        layoutWidth = 0;
        layoutHeight = 0;
    }

    /**
    PRE: the OpenGL 2 viewport is the given one.
    @param gl OpenGL context
    @param inComposition the texture to draw
    @param palette the colors of its texels
    @param selectedPatch the patch to highlight, or -1 for none
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL2 gl, DoomTextureComposition inComposition, RGBColorPalette palette, int selectedPatch,
                     int viewportWidth, int viewportHeight)
    {
        if ( inComposition != composition ) {
            pictureRenderer.releaseImages(gl);
        }
        if ( layout == null || inComposition != composition || viewportWidth != layoutWidth ||
             viewportHeight != layoutHeight ) {
            layout = new DoomTextureCompositionLayout(inComposition, viewportWidth, viewportHeight,
                frameRenderer.getLabelImageCache());
            composition = inComposition;
            layoutWidth = viewportWidth;
            layoutHeight = viewportHeight;
        }
        pictureRenderer.draw(gl, composition.getTexture(), palette, layout.getTextureRectangle(), viewportWidth,
            viewportHeight);
        for ( int p = 0; p < composition.getPatchCount(); p++ ) {
            pictureRenderer.draw(gl, composition.getPatchPicture(p), palette, layout.getPatchRectangle(p),
                viewportWidth, viewportHeight);
        }
        list.clear();
        DoomTextureCompositionPainter.paint(list, composition, layout, selectedPatch, viewportWidth,
            frameRenderer.getLabelImageCache());
        frameRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Releases the images of the pictures and of the labels. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        pictureRenderer.releaseImages(gl);
        frameRenderer.disposeGlResources(gl);
        composition = null;
        layout = null;
    }
}
