package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachPair;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomSectorReachPairPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;

/**
The JOGL 4 member of the family of the `DoomSectorReachPairRenderer`s (`Jogl4DoomSectorReachPairRenderer`,
`Jogl2DoomSectorReachPairRenderer`, `WebGLDoomSectorReachPairRenderer`, `OpenGL4DoomSectorReachPairRenderer`,
`OpenGL1DoomSectorReachPairRenderer`); Java port of `WebGLDoomSectorReachPairRenderer` (TypeScript).

Draws a cell of the REJECT matrix of a map of the Doom engine in the HUD: the rows of `DoomSectorReachPairPainter` (its
two sectors and what its bit says) in the upper left corner of the view, with `Jogl4Gizmo2DDrawListRenderer`. The
sight line between both sectors goes in the scene, with `Jogl4DoomMapLineRenderer`.
*/
public class Jogl4DoomSectorReachPairRenderer
{
    private final Jogl4Gizmo2DDrawListRenderer labelRenderer;
    private final Gizmo2DDrawList labels;

    /**
    @param provider rasterizer of the rows
    */
    public Jogl4DoomSectorReachPairRenderer(LabelImageProvider provider)
    {
        labelRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        labels = new Gizmo2DDrawList();
    }

    /**
    PRE: the OpenGL 4 viewport is the given one.
    @param gl OpenGL context
    @param pair the cell of the REJECT matrix
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, DoomSectorReachPair pair, int viewportWidth, int viewportHeight)
    {
        labels.clear();
        DoomSectorReachPairPainter.paintHud(labels, pair);
        labelRenderer.draw(gl, labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Releases the images of the rows. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL4 gl)
    {
        labelRenderer.disposeGlResources(gl);
    }
}
