package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspPartitionLine;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomBspNodePainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo3DDrawListRenderer;

/**
The JOGL 4 member of the family of the `DoomBspNodeRenderer`s (`Jogl4DoomBspNodeRenderer`,
`Jogl2DoomBspNodeRenderer`, `WebGLDoomBspNodeRenderer`, `OpenGL4DoomBspNodeRenderer`,
`OpenGL1DoomBspNodeRenderer`); Java port of `WebGLDoomBspNodeRenderer` (TypeScript).

Draws a node of the BSP of a map of the Doom engine in the scene of the map: the frames of the boxes of its children
(of the colors of their boxes in the drawing of the tree, `DoomBspTreeLayout`), its clipped partition line, its arrow
and its square that `DoomBspNodePainter` makes, with `Jogl4Gizmo3DDrawListRenderer`, and over the whole view the
number of the node and the words of the frames, with `Jogl4Gizmo2DDrawListRenderer`. The figure is drawn without the
depth test, in the order the painter adds its parts, so that it is over what was drawn before and each part is over the
ones before it.
*/
public class Jogl4DoomBspNodeRenderer
{
    private final Jogl4Gizmo2DDrawListRenderer labelRenderer;
    private final Gizmo3DDrawList solids;
    private final Gizmo2DDrawList labels;

    /**
    @param provider rasterizer of the number of the node and of the words of the frames
    */
    public Jogl4DoomBspNodeRenderer(LabelImageProvider provider)
    {
        labelRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        solids = new Gizmo3DDrawList();
        labels = new Gizmo2DDrawList();
    }

    /**
    Draws a node. PRE: an OpenGL 4 context is current.
    @param index the index of the node among the nodes of its map
    @param root whether the node is the root of the tree of its map
    @param partition the part of its partition line to draw, or null for none
    @param height the height of the plane of the figure, in map units
    @param rightColor the color of the frame of the right child, or null for yellow
    @param leftColor the color of the frame of the left child, or null for yellow
    */
    public void draw(GL4 gl, Camera camera, int index, boolean root, DoomBspNode node,
                     DoomBspPartitionLine partition, double height, ColorRgb rightColor, ColorRgb leftColor)
    {
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomBspNodePainter.paintNode(solids, node, partition, height, camera, rightColor, leftColor);
        DoomBspNodePainter.paintLabels(labels, index, root, node, height, camera, rightColor, leftColor);
        final boolean depthTest = gl.glIsEnabled(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_DEPTH_TEST);
        Jogl4Gizmo3DDrawListRenderer.draw(gl, solids, camera.calculateProjectionMatrix());
        if ( depthTest ) {
            gl.glEnable(GL4.GL_DEPTH_TEST);
        }
        labelRenderer.draw(gl, labels, 0, 0, (int)camera.getViewportXSize(), (int)camera.getViewportYSize(), 0, 0);
    }

    /**
    Releases the images of the labels. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL4 gl)
    {
        labelRenderer.disposeGlResources(gl);
    }
}
