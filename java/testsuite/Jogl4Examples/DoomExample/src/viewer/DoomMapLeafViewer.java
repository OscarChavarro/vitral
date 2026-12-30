package viewer;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafBoundary;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.viewer.doom.DoomMapWallPicker;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4DoomBspLeafRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomSurfaceListRenderer;

/**
Java port of the `DoomMapLeafViewer` of the TypeScript WebGL port.

The leaves of the BSP of a map of the Doom engine (its sub sectors) in the scene of the map that `DoomMapViewer` shows.
It keeps the boundary of each leaf (`DoomBspLeafBoundary`: the walls, on its line segments, and the openings, on the
partition lines of the nodes above it), made from their convex polygons (`DoomBspLeafPolygons`) the first time they are
selected.

With one leaf selected it draws the map itself, in two parts: the leaf (`DoomMapSurfaces.ofLeaves`) with its surfaces
and images and without wires, whatever the configuration of the viewer says, and the rest of the map
(`DoomMapSurfaces.withoutLeaves`) as the configuration says, which in the plan view of the leaves is only its wires.
Over them it draws the figure of the leaf (`DoomBspLeafPainter`, with `Jogl4DoomBspLeafRenderer`): its walls in yellow
with a mark into the leaf, its openings in dashed cyan with the node of each one, its name at its center, and its table
in the upper left corner. With all of them selected it draws the whole map with its surfaces and every leaf over it,
thin, with the names of those that are wide enough on the screen.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map, or the selected
leaf with what is around it, and `pick` finds the leaf of the surface under the pointer (`DoomMapWallPicker`), in the
plan view and at the eyes of the player.
*/
public class DoomMapLeafViewer
{
    /// The distance from a leaf to the side of the box that the view frames, in map units
    public static final double LEAF_MARGIN = 256.0;
    private static final int NONE = -2;
    private static final int ALL = -1;

    private final Jogl4DoomBspLeafRenderer renderer;
    private DoomMap map;
    private DoomMapMedia media;
    private Jogl4DoomImageRenderer images;
    private DoomBspTree tree;
    /// The boundaries of the leaves, made the first time a leaf is selected, or null before
    private ArrayList<DoomBspLeafBoundary> boundaries;
    private int selected;
    /// The surfaces of the selected leaves, and those of the rest of the map, or null
    private Jogl4DoomSurfaceListRenderer leaves;
    private Jogl4DoomSurfaceListRenderer rest;
    /// The renderers of a selection before, whose GPU copies are released with the next frame
    private final ArrayList<Jogl4DoomSurfaceListRenderer> stale;

    public DoomMapLeafViewer()
    {
        renderer = new Jogl4DoomBspLeafRenderer(AwtSystem::calculateLabelImage);
        map = null;
        media = null;
        images = null;
        tree = null;
        boundaries = null;
        selected = NONE;
        leaves = null;
        rest = null;
        stale = new ArrayList<Jogl4DoomSurfaceListRenderer>();
    }

    /**
    Takes the leaves of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public void setMap(DoomMap inMap, DoomMapMedia inMedia, Jogl4DoomImageRenderer inImages)
    {
        unselectAll();
        map = inMap;
        media = inMedia;
        images = inImages;
        tree = new DoomBspTree(inMap.getNodes());
        boundaries = null;
    }

    public void selectAllLeaves()
    {
        unselectAll();
        selected = ALL;
        prepareTheSurfaces();
    }

    /**
    Selects only a leaf, by its index among the leaves of the map; an index out of them selects none
    */
    public void selectLeaf(int index)
    {
        unselectAll();
        if ( map == null || index < 0 || index >= map.getLeaves().size() ) {
            return;
        }
        selected = index;
        prepareTheSurfaces();
    }

    /**
    The boundaries of the leaves, and the surfaces of the selected ones and of the rest of the map
    */
    private void prepareTheSurfaces()
    {
        if ( map == null || media == null || images == null ) {
            return;
        }
        ensureBoundaries();
        final ArrayList<Integer> selectedLeaves = new ArrayList<Integer>();
        if ( selected == ALL ) {
            for ( int i = 0; i < map.getLeaves().size(); i++ ) {
                selectedLeaves.add(i);
            }
        }
        else {
            selectedLeaves.add(selected);
        }
        leaves = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.ofLeaves(map, media, selectedLeaves), images);
        rest = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.withoutLeaves(map, media, selectedLeaves), images);
    }

    private void ensureBoundaries()
    {
        if ( boundaries != null || map == null ) {
            return;
        }
        final DoomBspLeafPolygons polygons = new DoomBspLeafPolygons(map);
        final ArrayList<DoomBspLeafBoundary> made = new ArrayList<DoomBspLeafBoundary>();
        for ( int i = 0; i < map.getLeaves().size(); i++ ) {
            made.add(new DoomBspLeafBoundary(map, tree, polygons.getPolygon(i), i));
        }
        boundaries = made;
    }

    public void unselectAll()
    {
        selected = NONE;
        if ( leaves != null ) {
            stale.add(leaves);
        }
        if ( rest != null ) {
            stale.add(rest);
        }
        leaves = null;
        rest = null;
    }

    public boolean hasSelection()
    {
        return selected != NONE;
    }

    /**
    Whether leaves are drawn, so that this viewer draws the map
    */
    public boolean drawsTheMap()
    {
        return leaves != null && rest != null;
    }

    /**
    Whether a leaf, or all of them with -1, is what is selected
    */
    public boolean isSelected(int leaf)
    {
        return hasSelection() && selected == (leaf < 0 ? ALL : leaf);
    }

    /**
    The boundary of the selected leaf, when there is only one, or null
    */
    public DoomBspLeafBoundary getSelectedBoundary()
    {
        return boundaries == null || selected < 0 ? null : boundaries.get(selected);
    }

    /**
    Whether a wall of the selected leaves scrolls
    */
    public boolean hasScrollingSurfaces()
    {
        return leaves != null && leaves.hasScrollingSurfaces();
    }

    /**
    Whether an image of the selected leaves is animated
    */
    public boolean hasAnimatedImages()
    {
        return leaves != null && leaves.hasAnimatedImages();
    }

    /**
    The leaf of the surface under a pixel, in the plan view and at the eyes of the player
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the leaf among the leaves of the map, or -1 for none
    */
    public int pick(Camera camera, double x, double y)
    {
        if ( map == null || media == null ) {
            return -1;
        }
        return new DoomMapWallPicker(map, media).pickLeaf(camera, x, y);
    }

    /**
    Puts a camera over the selected leaves, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        final DoomBspLeafBoundary boundary = getSelectedBoundary();
        if ( boundary == null || boundary.getEdgeCount() == 0 ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        double lowX = Double.MAX_VALUE;
        double lowY = Double.MAX_VALUE;
        double highX = -Double.MAX_VALUE;
        double highY = -Double.MAX_VALUE;
        for ( int i = 0; i < boundary.getEdgeCount(); i++ ) {
            final Vector2Dd corner = boundary.getEdgeStart(i);
            lowX = Math.min(lowX, corner.x());
            lowY = Math.min(lowY, corner.y());
            highX = Math.max(highX, corner.x());
            highY = Math.max(highY, corner.y());
        }
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(lowX - LEAF_MARGIN, lowY - LEAF_MARGIN, minimum.z()),
            new Vector3Dd(highX + LEAF_MARGIN, highY + LEAF_MARGIN, maximum.z()));
    }

    /**
    Draws the map with the selected leaves: first the leaves with their surfaces, so that the rest of the map, drawn as
    the configuration says, is hidden behind them and not over them. PRE: an OpenGL 4 context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public void drawMap(GL4 gl, Camera camera, RendererConfiguration quality, int tic)
    {
        releaseStale(gl);
        if ( leaves == null || rest == null ) {
            return;
        }
        leaves.draw(gl, camera, surfacesOf(quality), tic);
        rest.draw(gl, camera, quality, tic);
    }

    /**
    Draws the figures of the selected leaves over what was drawn before, or nothing. PRE: an OpenGL 4 context is
    current.
    */
    public void draw(GL4 gl, Camera camera)
    {
        draw(gl, camera, -1);
    }

    /**
    Draws the figures of the selected leaves over what was drawn before, or nothing. PRE: an OpenGL 4 context is
    current.
    @param selectedLineSegment a line segment of the selected leaf whose row of its table is white, or -1 for none
    */
    public void draw(GL4 gl, Camera camera, int selectedLineSegment)
    {
        if ( map == null || boundaries == null || selected == NONE ) {
            return;
        }
        if ( selected == ALL ) {
            renderer.draw(gl, camera, map, boundaries, false);
        }
        else {
            final ArrayList<DoomBspLeafBoundary> one = new ArrayList<DoomBspLeafBoundary>();
            one.add(boundaries.get(selected));
            renderer.draw(gl, camera, map, one, true, selectedLineSegment);
        }
    }

    /**
    The configuration of the selected leaves: the one of the viewer, with its surfaces and nothing else
    */
    private static RendererConfiguration surfacesOf(RendererConfiguration quality)
    {
        final RendererConfiguration surfaces = new RendererConfiguration();
        surfaces.clone(quality);
        surfaces.setSurfaces(true);
        surfaces.setWires(false);
        surfaces.setPoints(false);
        surfaces.setBoundingVolume(false);
        surfaces.setNormals(false);
        surfaces.setTrianglesNormals(false);
        surfaces.setSelectionCorners(false);
        return surfaces;
    }

    private void releaseStale(GL4 gl)
    {
        for ( int i = 0; i < stale.size(); i++ ) {
            stale.get(i).release(gl);
        }
        stale.clear();
    }

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the leaves is current.
    */
    public void dispose(GL4 gl)
    {
        unselectAll();
        releaseStale(gl);
        renderer.disposeGlResources(gl);
    }
}
