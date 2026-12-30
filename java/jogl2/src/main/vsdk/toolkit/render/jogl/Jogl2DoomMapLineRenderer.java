package vsdk.toolkit.render.jogl;

// Java classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineSideFrame;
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
`Jogl2Gizmo2DDrawListRenderer`. The oriented edges of the lines (`DoomMapLineSideFrame`) are drawn the same way, with
their marks. The lines and the points are drawn with the depth buffer as it is: whoever calls it clears it first to draw
them over what was drawn before.
*/
public class Jogl2DoomMapLineRenderer
{
    private final Jogl2Gizmo2DDrawListRenderer labelRenderer;
    private final Gizmo3DDrawList solids;
    private final Gizmo2DDrawList labels;

    /**
    @param provider rasterizer of the numbers of the vertices
    */
    public Jogl2DoomMapLineRenderer(LabelImageProvider provider)
    {
        labelRenderer = new Jogl2Gizmo2DDrawListRenderer(provider);
        solids = new Gizmo3DDrawList();
        labels = new Gizmo2DDrawList();
    }

    /**
    Draws all the lines of a map, with all its vertices. PRE: an OpenGL 2 context is current.
    @param frames the lines to draw
    @param columns the vertices to draw, with their numbers
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public void drawAll(GL2 gl, Camera camera, ArrayList<DoomMapLineFrame> frames,
                        ArrayList<DoomMapVertexColumn> columns, Vector3Dd notePosition, String note)
    {
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomMapLinePainter.paintFrames(solids, frames, camera, false);
        paintColumns(columns, camera);
        drawLists(gl, camera, notePosition, note);
    }

    /**
    Draws a line alone, larger, with its two vertices. PRE: an OpenGL 2 context is current.
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public void drawOne(GL2 gl, Camera camera, DoomMapLineFrame frame, Vector3Dd notePosition, String note)
    {
        final ArrayList<DoomMapLineFrame> frames = new ArrayList<DoomMapLineFrame>();
        frames.add(frame);
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomMapLinePainter.paintFrames(solids, frames, camera, true);
        paintEnds(frame, camera);
        drawLists(gl, camera, notePosition, note);
    }

    /**
    Draws all the oriented edges of a map, with all its vertices. PRE: an OpenGL 2 context is current.
    @param sides the edges to draw
    @param columns the vertices to draw, with their numbers
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public void drawAllSides(GL2 gl, Camera camera, ArrayList<DoomMapLineSideFrame> sides,
                             ArrayList<DoomMapVertexColumn> columns, Vector3Dd notePosition, String note)
    {
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomMapLinePainter.paintSides(solids, sides, camera, DoomMapLinePainter.WIDTH,
            DoomMapLinePainter.MARK_LENGTH);
        paintColumns(columns, camera);
        drawLists(gl, camera, notePosition, note);
    }

    /**
    Draws the oriented edges of a side, thick and with their vertices, among the other edges of its sector, thin.
    PRE: an OpenGL 2 context is current.
    @param sides the edges of the side: one, unless several lines share it
    @param sectorSides the other edges of the sector of the side
    @param notePosition where a line of the 3D model with a note is, or null for none
    @param note the text of the note
    */
    public void drawSide(GL2 gl, Camera camera, ArrayList<DoomMapLineSideFrame> sides,
                         ArrayList<DoomMapLineSideFrame> sectorSides, Vector3Dd notePosition, String note)
    {
        camera.updateVectors();
        solids.clear();
        labels.clear();
        DoomMapLinePainter.paintSides(solids, sectorSides, camera, DoomMapLinePainter.RING_SIDE_WIDTH,
            DoomMapLinePainter.MARK_LENGTH);
        DoomMapLinePainter.paintSides(solids, sides, camera, DoomMapLinePainter.SELECTED_SIDE_WIDTH,
            DoomMapLinePainter.EMPHASIZED_MARK_LENGTH);
        for ( int i = 0; i < sides.size(); i++ ) {
            paintEnds(sides.get(i).getFrame(), camera);
        }
        drawLists(gl, camera, notePosition, note);
    }

    private void paintColumns(ArrayList<DoomMapVertexColumn> columns, Camera camera)
    {
        for ( int i = 0; i < columns.size(); i++ ) {
            DoomMapVertexPainter.paintPoints(solids, columns.get(i), false);
            DoomMapVertexPainter.paintLabel(labels, columns.get(i), camera, 0.0, false);
        }
    }

    private void paintEnds(DoomMapLineFrame frame, Camera camera)
    {
        DoomMapVertexPainter.paintPoints(solids, frame.getStart(), true);
        DoomMapVertexPainter.paintPoints(solids, frame.getEnd(), true);
        DoomMapLinePainter.paintLabels(labels, frame, camera, labelRenderer.getLabelImageCache());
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
