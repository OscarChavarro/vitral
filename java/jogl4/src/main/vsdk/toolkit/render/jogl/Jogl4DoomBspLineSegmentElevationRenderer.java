package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomBspLineSegmentElevationPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;

/**
The JOGL 4 member of the family of the `DoomBspLineSegmentElevationRenderer`s
(`Jogl4DoomBspLineSegmentElevationRenderer`, `Jogl2DoomBspLineSegmentElevationRenderer`,
`WebGLDoomBspLineSegmentElevationRenderer`, `OpenGL4DoomBspLineSegmentElevationRenderer`,
`OpenGL1DoomBspLineSegmentElevationRenderer`); Java port of `WebGLDoomBspLineSegmentElevationRenderer` (TypeScript).

Draws a `DoomBspLineSegmentElevation` over a viewport, as a HUD: the wall of the side of the line of a line segment of
the BSP of a map of the Doom engine, with `Jogl4DoomLineSideElevationRenderer`, the renderer of the elevations of the
sides, and over it the span of the line segment that `DoomBspLineSegmentElevationPainter` marks (the veil over the rest
of the wall, the cuts of the BSP, the frame of the span and its name), with `Jogl4Gizmo2DDrawListRenderer`.
*/
public class Jogl4DoomBspLineSegmentElevationRenderer
{
    private final Jogl4DoomLineSideElevationRenderer sideRenderer;
    private final Jogl4Gizmo2DDrawListRenderer spanRenderer;
    private final Gizmo2DDrawList list;

    /**
    @param provider rasterizer of the names of the side and of the line segment
    */
    public Jogl4DoomBspLineSegmentElevationRenderer(LabelImageProvider provider)
    {
        sideRenderer = new Jogl4DoomLineSideElevationRenderer(provider);
        spanRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
    }

    /**
    PRE: the OpenGL 4 viewport is the given one.
    @param gl OpenGL context
    @param elevation the wall of the side and the span of the line segment
    @param images the images of the map of the line segment
    @param tic the tic of the animations, from 0
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, DoomBspLineSegmentElevation elevation, Jogl4DoomImageRenderer images, int tic,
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
    public void disposeGlResources(GL4 gl)
    {
        sideRenderer.disposeGlResources(gl);
        spanRenderer.disposeGlResources(gl);
    }
}
