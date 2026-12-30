package vsdk.toolkit.render.jogl;

// Java classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomMapVertexPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomMapVertexRenderer`s (`Jogl4DoomMapVertexRenderer`,
`Jogl2DoomMapVertexRenderer`, `WebGLDoomMapVertexRenderer`, `OpenGL2DoomMapVertexRenderer`,
`OpenGL1DoomMapVertexRenderer`).

Draws vertices of a map of the Doom engine in the scene of the map: the white boxes and the red points that
`DoomMapVertexPainter` makes for each column, with `Jogl2Gizmo3DDrawListRenderer`, and over the whole view their indexes, with
`Jogl2Gizmo2DDrawListRenderer`. The boxes and the points are drawn with the depth buffer as it is: whoever calls it
clears it first to draw them over what was drawn before.
*/
public class Jogl2DoomMapVertexRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer labelRenderer;
    private final Gizmo3DDrawList solids;
    private final Gizmo2DDrawList labels;

    /**
    @param provider rasterizer of the indexes of the vertices
    */
    public Jogl2DoomMapVertexRenderer(LabelImageProvider provider)
    {
        labelRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        solids = new Gizmo3DDrawList();
        labels = new Gizmo2DDrawList();
    }

    /**
    Draws some columns over the whole viewport of a camera. PRE: an OpenGL 2 context is current.
    @param columns the vertices to draw
    @param emphasized whether they are drawn larger, as a vertex alone is
    @param notePosition where a vertex of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public void draw(GL2 gl, Camera camera, ArrayList<DoomMapVertexColumn> columns, boolean emphasized,
                     Vector3Dd notePosition, String note)
    {
        if ( columns.isEmpty() && notePosition == null ) {
            return;
        }
        final double boxSize = DoomMapVertexPainter.getBoxSize(camera);
        camera.updateVectors();
        solids.clear();
        labels.clear();
        for ( int i = 0; i < columns.size(); i++ ) {
            DoomMapVertexPainter.paintBox(solids, columns.get(i), boxSize, emphasized);
        }
        for ( int i = 0; i < columns.size(); i++ ) {
            DoomMapVertexPainter.paintPoints(solids, columns.get(i), emphasized);
            DoomMapVertexPainter.paintLabel(labels, columns.get(i), camera, boxSize, emphasized);
        }
        if ( notePosition != null ) {
            DoomMapVertexPainter.paintNote(labels, notePosition, note, camera, labelRenderer.getLabelImageCache());
        }
        Jogl2Gizmo3DDrawListRenderer.draw(gl, solids, camera.calculateProjectionMatrix());
        labelRenderer.draw(gl, labels, 0, 0, (int)camera.getViewportXSize(), (int)camera.getViewportYSize(), 0, 0);
    }

    /**
    Releases the images of the indexes. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        labelRenderer.disposeGlResources(gl);
    }
}
