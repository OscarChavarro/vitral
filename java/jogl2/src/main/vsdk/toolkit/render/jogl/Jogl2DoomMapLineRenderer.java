package vsdk.toolkit.render.jogl;

// Java classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomMapLinePainter;
import vsdk.toolkit.render.doom.DoomMapVertexPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo2DDrawListRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
The JOGL 2 (fixed pipeline) member of the family of the `DoomMapLineRenderer`s (`Jogl4DoomMapLineRenderer`,
`Jogl2DoomMapLineRenderer`, `WebGLDoomMapLineRenderer`, `OpenGL4DoomMapLineRenderer`,
`OpenGL1DoomMapLineRenderer`).

Draws lines of a map of the Doom engine in the scene of the map: the yellow quadrilaterals that `DoomMapLinePainter`
makes for each frame and over them the vertices as red points (`DoomMapVertexPainter`), with
`Jogl2Gizmo3DDrawListRenderer`, and over the whole view the numbers of the vertices, with
`Jogl2Gizmo2DDrawListRenderer`. The lines and the points are drawn with the depth buffer as it is: whoever calls it
clears it first to draw them over what was drawn before.
*/
public class Jogl2DoomMapLineRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer labelRenderer;
    private final Gizmo3DDrawList solids;
    private final Gizmo2DDrawList labels;

    /**
    2param provider rasterizer of the numbers of the vertices
    */
    public Jogl2DoomMapLineRenderer(LabelImageProvider provider)
    {
        labelRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        solids = new Gizmo3DDrawList();
        labels = new Gizmo2DDrawList();
    }

    /**
    Draws all the lines of a map, with all its vertices. PRE: an OpenGL 2 context is current.
    2param frames the lines to draw
    2param columns the vertices to draw, with their numbers
    2param notePosition where a line of the 3D model with a note is, or null for none
    2param note the text of the note
    */
    public void drawAll(GL2 gl, Camera camera, ArrayList<DoomMapLineFrame> frames,
                        ArrayList<DoomMapVertexColumn> columns, Vector3Dd notePosition, String note)
    {
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomMapLinePainter.paintFrames(solids, frames, camera, false);
        for ( int i = 0; i < columns.size(); i++ ) {
            DoomMapVertexPainter.paintPoints(solids, columns.get(i), false);
            DoomMapVertexPainter.paintLabel(labels, columns.get(i), camera, 0.0, false);
        }
        drawLists(gl, camera, notePosition, note);
    }

    /**
    Draws a line alone, larger, with its two vertices. PRE: an OpenGL 2 context is current.
    2param notePosition where a line of the 3D model with a note is, or null for none
    2param note the text of the note
    */
    public void drawOne(GL2 gl, Camera camera, DoomMapLineFrame frame, Vector3Dd notePosition, String note)
    {
        final ArrayList<DoomMapLineFrame> frames = new ArrayList<DoomMapLineFrame>();
        frames.add(frame);
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomMapLinePainter.paintFrames(solids, frames, camera, true);
        DoomMapVertexPainter.paintPoints(solids, frame.getStart(), true);
        DoomMapVertexPainter.paintPoints(solids, frame.getEnd(), true);
        DoomMapLinePainter.paintLabels(labels, frame, camera, labelRenderer.getLabelImageCache());
        drawLists(gl, camera, notePosition, note);
    }

    private void drawLists(GL2 gl, Camera camera, Vector3Dd notePosition, String note)
    {
        if ( notePosition != null ) {
            DoomMapVertexPainter.paintNote(labels, notePosition, note, camera, labelRenderer.getLabelImageCache());
        }
        Jogl2Gizmo3DDrawListRenderer.draw(gl, solids, camera.calculateProjectionMatrix());
        labelRenderer.draw(gl, labels, 0, 0, (int)camera.getViewportXSize(), (int)camera.getViewportYSize(), 0, 0);
    }

    /**
    Releases the images of the numbers. PRE: the OpenGL context that drew them is current.
    */
    public void disposeGlResources(GL2 gl)
    {
        labelRenderer.disposeGlResources(gl);
    }
}
