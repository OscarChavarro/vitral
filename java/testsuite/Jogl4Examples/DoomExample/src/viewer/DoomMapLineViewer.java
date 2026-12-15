package viewer;

import java.util.ArrayList;
import java.util.function.Supplier;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.linealAlgebra.Vector2Di;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.viewer.doom.DoomMapLinePick;
import vsdk.toolkit.gui.viewer.doom.DoomMapLinePicker;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.jogl.Jogl4DoomMapLineRenderer;

/**
The lines of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows: the upright frame of each line
of the map (`DoomMapLineFrame`), drawn in yellow with `Jogl4DoomMapLineRenderer`. It draws the lines that are selected
(all of them, with the numbers of all the vertices; one of them, with the numbers of its two vertices; or none), and
puts a camera over them in a plan view (`DoomViewerPlanView`) that frames the whole map or the selected line with what
is around it. `pick` finds the line under the pointer (`DoomMapLinePicker`); one that only the 3D model has gets a note
beside it.
*/
public class DoomMapLineViewer
{
    /// The distance from a line alone to the side of the box that the view frames, in map units
    public static final double CONTEXT_DISTANCE = 512.0;
    private static final int NONE = -2;
    private static final int ALL = -1;

    private final Jogl4DoomMapLineRenderer renderer;
    private ArrayList<DoomMapLineFrame> frames;
    private ArrayList<DoomMapVertexColumn> columns;
    private int selected;
    /// The finder of lines, made the first time the user picks one of the map
    private DoomMapLinePicker picker;
    /// The line with a note, or null
    private DoomMapLinePick noted;

    public DoomMapLineViewer()
    {
        renderer = new Jogl4DoomMapLineRenderer(AwtSystem::calculateLabelImage);
        frames = new ArrayList<DoomMapLineFrame>();
        columns = new ArrayList<DoomMapVertexColumn>();
        selected = NONE;
        picker = null;
        noted = null;
    }

    /**
    Takes the lines of a map, none of them selected
    */
    public void setMap(DoomMap map)
    {
        frames = DoomMapLineFrame.framesOf(map);
        columns = DoomMapVertexColumn.columnsOf(map);
        picker = null;
        unselectAllLines();
    }

    public void selectAllLines()
    {
        selected = ALL;
        noted = null;
    }

    /**
    Selects only a line, by its index among the lines of the map; an index out of them selects none
    */
    public void selectLine(int index)
    {
        unselectAllLines();
        if ( index >= 0 && index < frames.size() ) {
            selected = index;
        }
    }

    public void unselectAllLines()
    {
        selected = NONE;
        noted = null;
    }

    public boolean hasSelection()
    {
        return selected != NONE;
    }

    /**
    Whether a line, or all of them with -1, is what is selected
    */
    public boolean isSelected(int line)
    {
        return hasSelection() && selected == (line < 0 ? ALL : line);
    }

    /**
    Finds the line under the pointer, and shows the note of one that only the 3D model has, instead of the note before
    it.
    @param surfacesOf gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line among the lines of the map, or -1 when it is not one of them
    */
    public int pick(Camera camera, Supplier<DoomMapSurfaces> surfacesOf, double x, double y)
    {
        if ( picker == null ) {
            final DoomMapSurfaces surfaces = surfacesOf.get();
            picker = new DoomMapLinePicker(frames);
            for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
                picker.addSurface(surfaces.getSurface(i));
            }
        }
        final DoomMapLinePick pick = picker.pick(camera, x, y);
        if ( pick == null || pick.getKind() == DoomMapLinePick.MAP_LINE ) {
            noted = null;
            return pick == null ? -1 : pick.getLine();
        }
        noted = pick;
        return -1;
    }

    /**
    Puts a camera over the selected lines, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        if ( selected < 0 ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        final Vector2Di start = frames.get(selected).getStart().getPosition();
        final Vector2Di end = frames.get(selected).getEnd().getPosition();
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(Math.min(start.x(), end.x()) - CONTEXT_DISTANCE,
                Math.min(start.y(), end.y()) - CONTEXT_DISTANCE, minimum.z()),
            new Vector3Dd(Math.max(start.x(), end.x()) + CONTEXT_DISTANCE,
                Math.max(start.y(), end.y()) + CONTEXT_DISTANCE, maximum.z()));
    }

    /**
    Draws the selected lines. PRE: an OpenGL 4 context is current.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public void draw(GL4 gl, Camera camera, boolean overTheScene)
    {
        if ( !hasSelection() ) {
            return;
        }
        if ( overTheScene ) {
            gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        }
        final Vector3Dd position = noted == null ? null : noted.getPosition();
        final String note = noted == null ? "" : noted.getNote();
        if ( selected >= 0 ) {
            renderer.drawOne(gl, camera, frames.get(selected), position, note);
        }
        else {
            renderer.drawAll(gl, camera, frames, columns, position, note);
        }
    }

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the lines is current.
    */
    public void dispose(GL4 gl)
    {
        renderer.disposeGlResources(gl);
    }
}
