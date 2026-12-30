package viewer;

import java.util.ArrayList;
import java.util.function.Supplier;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineSideFrame;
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
is around it. `pickLine` finds the line under the pointer (`DoomMapLinePicker`); one that only the 3D model has gets a
note beside it.

It also draws the oriented edges of the lines, which are their sides (`DoomMapLineSideFrame`): all of them, or one among
the other edges of its sector, which the plan view frames. Then `pickLineSide` finds the side of the line where the
pointer is. Either lines or sides are selected, never both.
*/
public class DoomMapLineViewer
{
    /// The distance from a line alone to the side of the box that the view frames, in map units
    public static final double CONTEXT_DISTANCE = 512.0;
    /// The distance from a sector to the side of the box that the view frames, in map units
    public static final double SECTOR_MARGIN = 256.0;
    private static final int NONE = -2;
    private static final int ALL = -1;

    private final Jogl4DoomMapLineRenderer renderer;
    private ArrayList<DoomMapLineFrame> frames;
    private ArrayList<DoomMapVertexColumn> columns;
    private ArrayList<DoomLine> lines;
    private ArrayList<DoomMapLineSideFrame> sides;
    /// The edges of the selected side, and the other ones of its sector
    private ArrayList<DoomMapLineSideFrame> selectedSides;
    private ArrayList<DoomMapLineSideFrame> sectorSides;
    private int selected;
    /// Whether what is selected are sides of the lines, instead of lines
    private boolean withSides;
    /// The finder of lines, made the first time the user picks one of the map
    private DoomMapLinePicker picker;
    /// The line with a note, or null
    private DoomMapLinePick noted;

    public DoomMapLineViewer()
    {
        renderer = new Jogl4DoomMapLineRenderer(AwtSystem::calculateLabelImage);
        frames = new ArrayList<DoomMapLineFrame>();
        columns = new ArrayList<DoomMapVertexColumn>();
        lines = new ArrayList<DoomLine>();
        sides = new ArrayList<DoomMapLineSideFrame>();
        selectedSides = new ArrayList<DoomMapLineSideFrame>();
        sectorSides = new ArrayList<DoomMapLineSideFrame>();
        selected = NONE;
        withSides = false;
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
        lines = map.getLines();
        sides = DoomMapLineSideFrame.framesOf(map);
        picker = null;
        unselectAll();
    }

    public void selectAllLines()
    {
        unselectAll();
        selected = ALL;
    }

    /**
    Selects only a line, by its index among the lines of the map; an index out of them selects none
    */
    public void selectLine(int index)
    {
        unselectAll();
        if ( index >= 0 && index < frames.size() ) {
            selected = index;
        }
    }

    public void selectAllLineSides()
    {
        unselectAll();
        selected = ALL;
        withSides = true;
    }

    /**
    Selects only a side, by its index among the sides of the map; a side that no line has selects none
    */
    public void selectLineSide(int index)
    {
        unselectAll();
        for ( int i = 0; i < sides.size(); i++ ) {
            if ( sides.get(i).getLineSide() == index ) {
                selectedSides.add(sides.get(i));
            }
        }
        if ( selectedSides.size() == 0 ) {
            return;
        }
        selected = index;
        withSides = true;
        for ( int i = 0; i < sides.size(); i++ ) {
            final DoomMapLineSideFrame side = sides.get(i);
            if ( side.getSector() == selectedSides.get(0).getSector() && side.getLineSide() != index ) {
                sectorSides.add(side);
            }
        }
    }

    /**
    Removes the selection, of lines or of sides
    */
    public void unselectAll()
    {
        selected = NONE;
        withSides = false;
        selectedSides = new ArrayList<DoomMapLineSideFrame>();
        sectorSides = new ArrayList<DoomMapLineSideFrame>();
        noted = null;
    }

    public boolean hasSelection()
    {
        return selected != NONE;
    }

    public boolean hasLineSelection()
    {
        return hasSelection() && !withSides;
    }

    public boolean hasLineSideSelection()
    {
        return hasSelection() && withSides;
    }

    /**
    Whether a line, or all of them with -1, is what is selected
    */
    public boolean isLineSelected(int line)
    {
        return hasLineSelection() && selected == (line < 0 ? ALL : line);
    }

    /**
    Whether a side, or all of them with -1, is what is selected
    */
    public boolean isLineSideSelected(int lineSide)
    {
        return hasLineSideSelection() && selected == (lineSide < 0 ? ALL : lineSide);
    }

    /**
    Finds the line under the pointer, and shows the note of one that only the 3D model has, instead of the note before
    it.
    @param surfacesOf gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line among the lines of the map, or -1 when it is not one of them
    */
    public int pickLine(Camera camera, Supplier<DoomMapSurfaces> surfacesOf, double x, double y)
    {
        final DoomMapLinePick pick = pick(camera, surfacesOf, x, y);
        return pick == null ? -1 : pick.getLine();
    }

    /**
    Finds the side of the nearest line where the pointer is, or its only side, with the same notes as pickLine. When
    that side is the selected one it gives the other side of the line, so that picking the same place again goes from
    one to the other: both edges are over each other where the line is.
    @return the index of the side among the sides of the map, or -1 when there is none
    */
    public int pickLineSide(Camera camera, Supplier<DoomMapSurfaces> surfacesOf, double x, double y)
    {
        final DoomMapLinePick pick = pick(camera, surfacesOf, x, y);
        if ( pick == null ) {
            return -1;
        }
        final DoomLine line = lines.get(pick.getLine());
        final int side = line.hasSide(pick.getSide()) ? pick.getSide() : 1 - pick.getSide();
        final boolean isSelected = isLineSideSelected(line.getSide(side));
        return line.getSide(isSelected && line.hasSide(1 - side) ? 1 - side : side);
    }

    /**
    The line of the map near the pointer, or null
    */
    private DoomMapLinePick pick(Camera camera, Supplier<DoomMapSurfaces> surfacesOf, double x, double y)
    {
        if ( picker == null ) {
            final DoomMapSurfaces surfaces = surfacesOf.get();
            picker = new DoomMapLinePicker(frames);
            for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
                picker.addSurface(surfaces.getSurface(i));
            }
        }
        final DoomMapLinePick pick = withSides ? picker.pickSide(camera, x, y) : picker.pick(camera, x, y);
        if ( pick == null || pick.getKind() == DoomMapLinePick.MAP_LINE ) {
            noted = null;
            return pick;
        }
        noted = pick;
        return null;
    }

    /**
    Puts a camera over the selected lines or sides, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        if ( selected < 0 ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        final ArrayList<DoomMapLineFrame> framed = new ArrayList<DoomMapLineFrame>();
        if ( withSides ) {
            for ( int i = 0; i < selectedSides.size(); i++ ) {
                framed.add(selectedSides.get(i).getFrame());
            }
            for ( int i = 0; i < sectorSides.size(); i++ ) {
                framed.add(sectorSides.get(i).getFrame());
            }
        }
        else {
            framed.add(frames.get(selected));
        }
        Vector2Di low = framed.get(0).getStart().getPosition();
        Vector2Di high = low;
        for ( int i = 0; i < framed.size(); i++ ) {
            final Vector2Di start = framed.get(i).getStart().getPosition();
            final Vector2Di end = framed.get(i).getEnd().getPosition();
            low = new Vector2Di(Math.min(low.x(), Math.min(start.x(), end.x())),
                Math.min(low.y(), Math.min(start.y(), end.y())));
            high = new Vector2Di(Math.max(high.x(), Math.max(start.x(), end.x())),
                Math.max(high.y(), Math.max(start.y(), end.y())));
        }
        final double distance = withSides ? SECTOR_MARGIN : CONTEXT_DISTANCE;
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(low.x() - distance, low.y() - distance, minimum.z()),
            new Vector3Dd(high.x() + distance, high.y() + distance, maximum.z()));
    }

    /**
    Draws the selected lines or sides. PRE: an OpenGL 4 context is current.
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
        final String note = noted == null ? "" : noted.getNote(withSides ? "sideDefs" : "lineDefs");
        if ( withSides && selected >= 0 ) {
            renderer.drawSide(gl, camera, selectedSides, sectorSides, position, note);
        }
        else if ( withSides ) {
            renderer.drawAllSides(gl, camera, sides, columns, position, note);
        }
        else if ( selected >= 0 ) {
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
