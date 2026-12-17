package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomBspLineSegmentElevationPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.doom.Jogl2DoomImageRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomBspLineSegmentElevationRenderer`s
(`Jogl4DoomBspLineSegmentElevationRenderer`, `Jogl2DoomBspLineSegmentElevationRenderer`,
`WebGLDoomBspLineSegmentElevationRenderer`, `OpenGL4DoomBspLineSegmentElevationRenderer`,
`OpenGL1DoomBspLineSegmentElevationRenderer`); Java port of `WebGLDoomBspLineSegmentElevationRenderer` (TypeScript).

Draws a `DoomBspLineSegmentElevation` over a viewport, as a HUD: the wall of the side of the line of a line segment of
the BSP of a map of the Doom engine, with `Jogl2DoomLineSideElevationRenderer`, the renderer of the elevations of the
sides, and over it the span of the line segment that `DoomBspLineSegmentElevationPainter` marks (the veil over the rest
of the wall, the cuts of the BSP, the frame of the span and its name), with `Jogl2Gizmo2DDrawListRenderer`.
*/
public class Jogl2DoomBspLineSegmentElevationRenderer
{
    private final Jogl2DoomLineSideElevationRenderer sideRenderer;
    private final Jogl2Gizmo2DDrawListRenderer spanRenderer;
    private final Gizmo2DDrawList list;

    /**
    @param provider rasterizer of the names of the side and of the line segment
    */
    public Jogl2DoomBspLineSegmentElevationRenderer(LabelImageProvider provider)
    {
        sideRenderer = new Jogl2DoomLineSideElevationRenderer(provider);
        spanRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
    }

    /**
    PRE: the OpenGL 2 viewport is the given one.
    @param gl OpenGL context
    @param elevation the wall of the side and the span of the line segment
    @param images the images of the map of the line segment
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL2 gl, DoomBspLineSegmentElevation elevation, Jogl2DoomImageRenderer images, int tic,
                     int viewportWidth, int viewportHeight)
    {
        sideRenderer.draw(gl, elevation.getSide(), images, tic, viewportWidth, viewportHeight);
        list.clear();
        DoomBspLineSegmentElevationPainter.paintSpan(list, elevation, viewportWidth, viewportHeight,
            spanRenderer.getLabelImageCache());
        spanRenderer.draw(gl, list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Releases the images of the names. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        sideRenderer.disposeGlResources(gl);
        spanRenderer.disposeGlResources(gl);
    }
}
