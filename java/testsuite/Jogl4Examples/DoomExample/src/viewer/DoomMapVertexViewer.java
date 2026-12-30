package viewer;

import java.util.ArrayList;
import java.util.function.Supplier;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.viewer.doom.DoomMapVertexPick;
import vsdk.toolkit.gui.viewer.doom.DoomMapVertexPicker;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.jogl.Jogl4DoomMapVertexRenderer;

/**
The vertices of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows: the columns of 3D vertices
of each vertex of the map (`DoomMapVertexColumn`), drawn with `Jogl4DoomMapVertexRenderer`. It draws the vertices that
are selected (all of them, one of them or none), and puts a camera over them in a plan view (`DoomViewerPlanView`)
that frames the whole map or shows the selected vertex with what is around it. `pick` finds the vertex under the
pointer (`DoomMapVertexPicker`); one that only the 3D model has gets a note beside it.
*/
public class DoomMapVertexViewer
{
    /// The distance from a vertex alone to the side of the box that the view frames, in map units
    public static final double CONTEXT_DISTANCE = 768.0;
    private static final int NONE = -2;
    private static final int ALL = -1;

    private final Jogl4DoomMapVertexRenderer renderer;
    private ArrayList<DoomMapVertexColumn> columns;
    private ArrayList<DoomMapVertexColumn> shown;
    private int selected;
    /// The finder of vertices, made the first time the user picks one of the map
    private DoomMapVertexPicker picker;
    /// The vertex with a note, or null
    private DoomMapVertexPick noted;

    public DoomMapVertexViewer()
    {
        renderer = new Jogl4DoomMapVertexRenderer(AwtSystem::calculateLabelImage);
        columns = new ArrayList<DoomMapVertexColumn>();
        shown = new ArrayList<DoomMapVertexColumn>();
        selected = NONE;
        picker = null;
        noted = null;
    }

    /**
    Takes the vertices of a map, none of them selected
    */
    public void setMap(DoomMap map)
    {
        columns = DoomMapVertexColumn.columnsOf(map);
        picker = null;
        unselectAllVertices();
    }

    public void selectAllVertices()
    {
        selected = ALL;
        noted = null;
        shown = columns;
    }

    /**
    Selects only a vertex, by its index among the vertices of the map; an index out of them selects none
    */
    public void selectVertex(int index)
    {
        unselectAllVertices();
        if ( index >= 0 && index < columns.size() ) {
            selected = index;
            shown.add(columns.get(index));
        }
    }

    public void unselectAllVertices()
    {
        selected = NONE;
        noted = null;
        shown = new ArrayList<DoomMapVertexColumn>();
    }

    public boolean hasSelection()
    {
        return selected != NONE;
    }

    /**
    Whether a vertex, or all of them with -1, is what is selected
    */
    public boolean isSelected(int vertex)
    {
        return hasSelection() && selected == (vertex < 0 ? ALL : vertex);
    }

    /**
    Finds the vertex under the pointer, and shows the note of one that only the 3D model has, instead of the note
    before it.
    @param surfacesOf gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the vertex among the vertices of the map, or -1 when it is not one of them
    */
    public int pick(Camera camera, Supplier<DoomMapSurfaces> surfacesOf, double x, double y)
    {
        if ( picker == null ) {
            final DoomMapSurfaces surfaces = surfacesOf.get();
            picker = new DoomMapVertexPicker(columns);
            for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
                picker.addSurface(surfaces.getSurface(i));
            }
        }
        final DoomMapVertexPick pick = picker.pick(camera, x, y);
        if ( pick == null || pick.getKind() == DoomMapVertexPick.MAP_VERTEX ) {
            noted = null;
            return pick == null ? -1 : pick.getVertex();
        }
        noted = pick;
        return -1;
    }

    /**
    Puts a camera over the selected vertices, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        if ( selected < 0 ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        final Vector2Di position = columns.get(selected).getPosition();
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(position.x() - CONTEXT_DISTANCE, position.y() - CONTEXT_DISTANCE, minimum.z()),
            new Vector3Dd(position.x() + CONTEXT_DISTANCE, position.y() + CONTEXT_DISTANCE, maximum.z()));
    }

    /**
    Draws the selected vertices. PRE: an OpenGL 4 context is current.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public void draw(GL4 gl, Camera camera, boolean overTheScene)
    {
        if ( shown.isEmpty() ) {
            return;
        }
        if ( overTheScene ) {
            gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        }
        renderer.draw(gl, camera, shown, selected >= 0, noted == null ? null : noted.getPosition(),
            noted == null ? "" : noted.getNote());
    }

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the vertices is current.
    */
    public void dispose(GL4 gl)
    {
        renderer.disposeGlResources(gl);
    }
}
