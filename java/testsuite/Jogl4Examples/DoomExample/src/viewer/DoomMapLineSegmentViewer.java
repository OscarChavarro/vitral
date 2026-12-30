package viewer;

import java.util.ArrayList;
import java.util.function.Supplier;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineSideFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.viewer.doom.DoomMapLinePick;
import vsdk.toolkit.gui.viewer.doom.DoomMapLinePicker;
import vsdk.toolkit.gui.viewer.doom.DoomMapWallPicker;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4DoomBspLineSegmentElevationRenderer;
import vsdk.toolkit.render.jogl.Jogl4DoomMapLineRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;

/**
Java port of the `DoomMapLineSegmentViewer` of the TypeScript WebGL port.

The line segments of the BSP of a map of the Doom engine (its segs) in the scene of the map that `DoomMapViewer` shows.
A line segment is the part of a side of a line that bounds a leaf of the BSP, so it is shown inside its leaf, with the
viewer of the leaves (`DoomMapLeafViewer`): the leaf with its surfaces among the wires of the rest of the map, its walls
and its openings, and its table in the upper left corner, where the row of the line segment is white. Over it the line
segment is an oriented edge (`DoomMapLineSideFrame.ofLineSegment`), drawn wide with its mark into the leaf and the
numbers of its vertices (`Jogl4DoomMapLineRenderer`), and its wall is seen from the front in the upper right corner: the
wall of the whole side of its line, as the viewer of the sides shows it, with the span of the line segment framed in
white, the rest of the wall under a veil and the cuts of the BSP in cyan (`DoomBspLineSegmentElevation`, with
`Jogl4DoomBspLineSegmentElevationRenderer`). With all of them selected it draws the whole map with its surfaces and every
line segment over it as an oriented edge, without the numbers of the vertices.

The plan view frames the leaf of the selected line segment, or the whole map. `pick` finds the line segment under the
pointer: in the plan view, the one of the side of the nearest line where the pointer is (`DoomMapLinePicker.pickSide`
and `DoomMap.findLineSegment`), or the one of the other side of the line when that one is selected; at the eyes of the
player, the one of the wall that is seen (`DoomMapWallPicker.pickLineSegment`).
*/
public class DoomMapLineSegmentViewer
{
    private static final int NONE = -2;
    private static final int ALL = -1;

    private final DoomMapLeafViewer leaves;
    private final Jogl4DoomMapLineRenderer edgeRenderer;
    private final Jogl4DoomBspLineSegmentElevationRenderer elevationRenderer;
    private DoomMap map;
    private DoomMapMedia media;
    /// The oriented edges of the line segments, made the first time all of them are selected, or null before
    private ArrayList<DoomMapLineSideFrame> edges;
    private int selected;
    /// The edge of the selected line segment, and its wall in the HUD, or null
    private DoomMapLineSideFrame selectedEdge;
    private DoomBspLineSegmentElevation elevation;
    /// The finder of lines, made the first time the user picks a line segment in the plan view
    private DoomMapLinePicker picker;
    /// An edge that only the 3D model has, picked last, with a note, or null
    private DoomMapLinePick noted;

    public DoomMapLineSegmentViewer()
    {
        leaves = new DoomMapLeafViewer();
        edgeRenderer = new Jogl4DoomMapLineRenderer(AwtSystem::calculateLabelImage);
        elevationRenderer = new Jogl4DoomBspLineSegmentElevationRenderer(AwtSystem::calculateLabelImage);
        map = null;
        media = null;
        edges = null;
        selected = NONE;
        selectedEdge = null;
        elevation = null;
        picker = null;
        noted = null;
    }

    /**
    Takes the line segments of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public void setMap(DoomMap inMap, DoomMapMedia inMedia, Jogl4DoomImageRenderer inImages)
    {
        unselectAll();
        map = inMap;
        media = inMedia;
        edges = null;
        picker = null;
        leaves.setMap(inMap, inMedia, inImages);
    }

    public void selectAllLineSegments()
    {
        unselectAll();
        if ( map == null ) {
            return;
        }
        if ( edges == null ) {
            edges = DoomMapLineSideFrame.framesOfLineSegments(map);
        }
        selected = ALL;
        leaves.selectAllLeaves();
    }

    /**
    Selects only a line segment, by its index among the line segments of the map; one out of them, or that no leaf has,
    selects none
    */
    public void selectLineSegment(int index)
    {
        unselectAll();
        if ( map == null || media == null || index < 0 || index >= map.getLineSegments().size() ) {
            return;
        }
        final int leaf = map.getLineSegmentLeaf(index);
        if ( leaf < 0 ) {
            return;
        }
        selected = index;
        selectedEdge = DoomMapLineSideFrame.ofLineSegment(map, index);
        elevation = new DoomBspLineSegmentElevation(map, media, index);
        leaves.selectLeaf(leaf);
    }

    public void unselectAll()
    {
        selected = NONE;
        selectedEdge = null;
        elevation = null;
        noted = null;
        leaves.unselectAll();
    }

    public boolean hasSelection()
    {
        return selected != NONE;
    }

    /**
    Whether a line segment, or all of them with -1, is what is selected
    */
    public boolean isSelected(int lineSegment)
    {
        return hasSelection() && selected == (lineSegment < 0 ? ALL : lineSegment);
    }

    /**
    Whether the leaves of the line segments are drawn, so that this viewer draws the map
    */
    public boolean drawsTheMap()
    {
        return leaves.drawsTheMap();
    }

    /**
    The wall of the selected line segment in the HUD, or null
    */
    public DoomBspLineSegmentElevation getElevation()
    {
        return elevation;
    }

    /**
    Whether a wall of the selected leaves scrolls
    */
    public boolean hasScrollingSurfaces()
    {
        return leaves.hasScrollingSurfaces();
    }

    /**
    Whether an image of the selected leaves is animated
    */
    public boolean hasAnimatedImages()
    {
        return leaves.hasAnimatedImages();
    }

    /**
    The line segment under a pixel; in the plan view an edge that only the 3D model has gets a note beside it instead,
    until the next call
    @param surfacesOf gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @param atTheEyes whether the camera is at the eyes of the player
    @return the index of the line segment among the line segments of the map, or -1 for none
    */
    public int pick(Camera camera, Supplier<DoomMapSurfaces> surfacesOf, double x, double y, boolean atTheEyes)
    {
        if ( map == null || media == null ) {
            return -1;
        }
        noted = null;
        if ( atTheEyes ) {
            return new DoomMapWallPicker(map, media).pickLineSegment(camera, x, y);
        }
        if ( picker == null ) {
            final DoomMapSurfaces surfaces = surfacesOf.get();
            picker = new DoomMapLinePicker(DoomMapLineFrame.framesOf(map));
            for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
                picker.addSurface(surfaces.getSurface(i));
            }
        }
        final DoomMapLinePick pick = picker.pickSide(camera, x, y);
        if ( pick == null ) {
            return -1;
        }
        if ( pick.getKind() != DoomMapLinePick.MAP_LINE ) {
            noted = pick;
            return -1;
        }
        final DoomLine line = map.getLines().get(pick.getLine());
        final int side = line.hasSide(pick.getSide()) ? pick.getSide() : 1 - pick.getSide();
        final Vector3Dd position = pick.getPosition();
        final int found = map.findLineSegment(pick.getLine(), side, position.x(), position.y());
        if ( found >= 0 && isSelected(found) && line.hasSide(1 - side) ) {
            final int other = map.findLineSegment(pick.getLine(), 1 - side, position.x(), position.y());
            return other >= 0 ? other : found;
        }
        return found;
    }

    /**
    Puts a camera over the leaf of the selected line segment, or over the whole map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        leaves.lookFromAbove(camera, minimum, maximum);
    }

    /**
    Draws the map with the leaves of the selected line segments, as the viewer of the leaves does. PRE: an OpenGL 4
    context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public void drawMap(GL4 gl, Camera camera, RendererConfiguration quality, int tic)
    {
        leaves.drawMap(gl, camera, quality, tic);
    }

    /**
    Draws the selected line segments over what was drawn before: one inside the figure of its leaf, or all of them.
    PRE: an OpenGL 4 context is current.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public void draw(GL4 gl, Camera camera, boolean overTheScene)
    {
        if ( !hasSelection() ) {
            return;
        }
        final Vector3Dd position = noted == null ? null : noted.getPosition();
        final String note = noted == null ? "" : noted.getNote("segs");
        if ( selectedEdge != null ) {
            leaves.draw(gl, camera, selected);
        }
        if ( overTheScene ) {
            gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        }
        if ( selectedEdge != null ) {
            final ArrayList<DoomMapLineSideFrame> one = new ArrayList<DoomMapLineSideFrame>();
            one.add(selectedEdge);
            edgeRenderer.drawSide(gl, camera, one, new ArrayList<DoomMapLineSideFrame>(), position, note);
        }
        else if ( edges != null ) {
            edgeRenderer.drawAllSides(gl, camera, edges, new ArrayList<DoomMapVertexColumn>(), position, note);
        }
    }

    /**
    Draws the wall of the selected line segment in the upper right corner of the viewport, or nothing. PRE: the
    OpenGL 4 viewport is the given one.
    @param images the images of the map
    @param tic the tic of the animations of the images, from 0
    */
    public void drawHud(GL4 gl, Jogl4DoomImageRenderer images, int tic, int viewportWidth, int viewportHeight)
    {
        if ( elevation != null ) {
            elevationRenderer.draw(gl, elevation, images, tic, viewportWidth, viewportHeight);
        }
    }

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the line segments is current.
    */
    public void dispose(GL4 gl)
    {
        unselectAll();
        leaves.dispose(gl);
        edgeRenderer.disposeGlResources(gl);
        elevationRenderer.disposeGlResources(gl);
    }
}
