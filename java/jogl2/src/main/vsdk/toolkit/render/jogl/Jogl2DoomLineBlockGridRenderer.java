package vsdk.toolkit.render.jogl;

// Java classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomLineBlockGridPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomLineBlockGridRenderer`s
(`Jogl4DoomLineBlockGridRenderer`, `Jogl2DoomLineBlockGridRenderer`, `WebGLDoomLineBlockGridRenderer`,
`OpenGL4DoomLineBlockGridRenderer`, `OpenGL1DoomLineBlockGridRenderer`); Java port of
`WebGLDoomLineBlockGridRenderer` (TypeScript).

Draws the BLOCKMAP of a map of the Doom engine in the scene of the map: the grid, the selected blocks and the lines of
their lists (or of every list) that `DoomLineBlockGridPainter` makes, with `Jogl2Gizmo3DDrawListRenderer`, and over the
whole view their words, with `Jogl2Gizmo2DDrawListRenderer`. The figure is drawn without the depth test, in the order
the painter adds its parts, so that it is over what was drawn before and each part is over the ones before it. The HUD
(drawHud) writes the rows of `DoomLineBlockGridPainter.paintHud` in the upper left corner of the view.
*/
public class Jogl2DoomLineBlockGridRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer labelRenderer;
    private final Gizmo3DDrawList solids;
    private final Gizmo2DDrawList labels;

    /**
    @param provider rasterizer of the words of the figure and of the rows of the HUD
    */
    public Jogl2DoomLineBlockGridRenderer(LabelImageProvider provider)
    {
        labelRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        solids = new Gizmo3DDrawList();
        labels = new Gizmo2DDrawList();
    }

    /**
    Draws the grid with some blocks and lines. PRE: an OpenGL 2 context is current.
    @param blocks the selected blocks, none for the whole grid
    @param lines the lines of the lists of the selected blocks, or of every list for the whole grid
    @param selectedLine the line of a selected word, drawn in white, or -1
    @param height the height of the plane of the figure, in map units
    */
    public void draw(GL2 gl, Camera camera, DoomLineBlockGrid grid, DoomMap map, ArrayList<Integer> blocks,
                     ArrayList<Integer> lines, int selectedLine, double height)
    {
        final boolean whole = blocks.isEmpty();
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomLineBlockGridPainter.paintGrid(solids, grid, height, camera);
        DoomLineBlockGridPainter.paintBlocks(solids, grid, blocks, height, camera);
        DoomLineBlockGridPainter.paintLines(solids, map, lines, selectedLine,
            whole ? DoomLineBlockGridPainter.LINE_WIDTH : DoomLineBlockGridPainter.BLOCK_LINE_WIDTH, height,
            camera);
        DoomLineBlockGridPainter.paintLabels(labels, grid, map, blocks, whole ? new ArrayList<>() : lines,
            selectedLine, height, camera);
        final boolean depthTest = gl.glIsEnabled(GL2.GL_DEPTH_TEST);
        gl.glDisable(GL2.GL_DEPTH_TEST);
        Jogl2Gizmo3DDrawListRenderer.draw(gl, solids, camera.calculateProjectionMatrix());
        if ( depthTest ) {
            gl.glEnable(GL2.GL_DEPTH_TEST);
        }
        labelRenderer.draw(gl, labels, 0, 0, (int)camera.getViewportXSize(), (int)camera.getViewportYSize(), 0, 0);
    }

    /**
    Writes the grid, or the selected blocks and their list, in the upper left corner of the view. PRE: an OpenGL 2
    context is current.
    @param block the block of a selected offset, or -1
    @param list the index of a selected list, or -1
    @param word the index of a selected word of the list, or -1
    */
    public void drawHud(GL2 gl, DoomLineBlockGrid grid, DoomMap map, int block, int list, int word,
                        int viewportWidth, int viewportHeight)
    {
        labels.clear();
        DoomLineBlockGridPainter.paintHud(labels, grid, map, block, list, word);
        labelRenderer.draw(gl, labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Releases the images of the labels. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        labelRenderer.disposeGlResources(gl);
    }
}
