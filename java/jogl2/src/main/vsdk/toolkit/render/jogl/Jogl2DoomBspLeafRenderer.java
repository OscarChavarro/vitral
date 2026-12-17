package vsdk.toolkit.render.jogl;

// Java classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafBoundary;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomBspLeafPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomBspLeafRenderer`s (`Jogl4DoomBspLeafRenderer`,
`Jogl2DoomBspLeafRenderer`, `WebGLDoomBspLeafRenderer`, `OpenGL4DoomBspLeafRenderer`,
`OpenGL1DoomBspLeafRenderer`); Java port of `WebGLDoomBspLeafRenderer` (TypeScript).

Draws leaves of the BSP of a map of the Doom engine (sub sectors) in the scene of the map: the dashed openings and the
walls with their marks that `DoomBspLeafPainter` makes, with `Jogl2Gizmo3DDrawListRenderer`, and over the whole view
their names, the numbers of the line segments and the nodes of the openings of a leaf alone, and its table in the upper
left corner, with `Jogl2Gizmo2DDrawListRenderer`. The figures are drawn without the depth test, in the order the
painter adds their parts, so that they are over what was drawn before and the walls are over the openings.
*/
public class Jogl2DoomBspLeafRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer labelRenderer;
    private final Gizmo3DDrawList solids;
    private final Gizmo2DDrawList labels;

    /**
    @param provider rasterizer of the names, the numbers and the rows of the table
    */
    public Jogl2DoomBspLeafRenderer(LabelImageProvider provider)
    {
        labelRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        solids = new Gizmo3DDrawList();
        labels = new Gizmo2DDrawList();
    }

    /**
    Draws leaves of a map. PRE: an OpenGL 2 context is current.
    @param boundaries the boundaries of the leaves to draw
    @param alone whether there is one leaf alone, with wide strokes, its numbers and its table, or the leaves are drawn
    among the others, thin; each one on the floor of its sector (DoomBspLeafPainter.getFigureHeight)
    */
    public void draw(GL2 gl, Camera camera, DoomMap map, ArrayList<DoomBspLeafBoundary> boundaries, boolean alone)
    {
        draw(gl, camera, map, boundaries, alone, -1);
    }

    /**
    Draws leaves of a map, and the row of a line segment white in the table of a leaf alone. PRE: an OpenGL 2
    context is current.
    @param selectedLineSegment the line segment whose row is white, or -1
    */
    public void draw(GL2 gl, Camera camera, DoomMap map, ArrayList<DoomBspLeafBoundary> boundaries, boolean alone,
                     int selectedLineSegment)
    {
        camera.updateVectors();
        solids.clear();
        labels.clear();
        for ( DoomBspLeafBoundary boundary : boundaries ) {
            final double height = DoomBspLeafPainter.getFigureHeight(map, boundary.getLeaf());
            DoomBspLeafPainter.paintLeaf(solids, map, boundary, height, camera, alone);
            DoomBspLeafPainter.paintLabels(labels, map, boundary, height, camera, alone);
        }
        if ( alone && boundaries.size() == 1 ) {
            DoomBspLeafPainter.paintHud(labels, map, boundaries.get(0), selectedLineSegment);
        }
        final boolean depthTest = gl.glIsEnabled(GL2.GL_DEPTH_TEST);
        gl.glDisable(GL2.GL_DEPTH_TEST);
        Jogl2Gizmo3DDrawListRenderer.draw(gl, solids, camera.calculateProjectionMatrix());
        if ( depthTest ) {
            gl.glEnable(GL2.GL_DEPTH_TEST);
        }
        labelRenderer.draw(gl, labels, 0, 0, (int)camera.getViewportXSize(), (int)camera.getViewportYSize(), 0, 0);
    }

    /**
    Releases the images of the labels. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        labelRenderer.disposeGlResources(gl);
    }
}
