package viewer;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachPair;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4DoomMapLineRenderer;
import vsdk.toolkit.render.jogl.Jogl4DoomSectorReachPairRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomSurfaceListRenderer;

/**
Java port of the `DoomMapSectorReachViewer` of the TypeScript WebGL port.

The REJECT matrix of a map of the Doom engine (`DoomSectorReachRejectionTable`) in the scene of the map that
`DoomMapViewer` shows. The matrix itself is drawn by its host (a presenter of hexViewer draws it with
`DoomSectorReachRejectionTablePainter`), which chooses one of its cells: a pair of sectors (`DoomSectorReachPair`).

With a cell chosen it draws the map in two parts, as `DoomMapSectorViewer` does for one sector: the two sectors with their
surfaces (`DoomMapSurfaces.ofSectors`) with their images and without wires, whatever the configuration of the viewer says,
and the rest of the map (`DoomMapSurfaces.withoutSectors`) as the configuration says, which in its plan view is only its
wires. Over them the sight line from the center of the first sector to the center of the second one is a yellow line of
the map with the numbers of both sectors at its ends (`Jogl4DoomMapLineRenderer`), and the HUD says which sectors they
are and what the bit of the pair says (`Jogl4DoomSectorReachPairRenderer`). With the matrix selected and no cell chosen
it draws nothing, and the viewer draws its map as the configuration says.

The plan view (`DoomViewerPlanView`) frames both sectors with what is around them, or the whole map.
*/
public class DoomMapSectorReachViewer
{
    /// The distance from the sectors to the side of the box that the view frames, in map units
    public static final double PAIR_MARGIN = 256.0;

    private final Jogl4DoomMapLineRenderer lineRenderer;
    private final Jogl4DoomSectorReachPairRenderer pairRenderer;
    private DoomMap map;
    private DoomMapMedia media;
    private Jogl4DoomImageRenderer images;
    /// Whether the matrix is selected
    private boolean selected;
    /// The chosen cell, or null
    private DoomSectorReachPair pair;
    /// The surfaces of the two sectors of the cell, and those of the rest of the map, or null
    private Jogl4DoomSurfaceListRenderer sectors;
    private Jogl4DoomSurfaceListRenderer rest;
    /// The renderers of a selection before, whose GPU copies are released with the next frame
    private final ArrayList<Jogl4DoomSurfaceListRenderer> stale;

    public DoomMapSectorReachViewer()
    {
        lineRenderer = new Jogl4DoomMapLineRenderer(AwtSystem::calculateLabelImage);
        pairRenderer = new Jogl4DoomSectorReachPairRenderer(AwtSystem::calculateLabelImage);
        map = null;
        media = null;
        images = null;
        selected = false;
        pair = null;
        sectors = null;
        rest = null;
        stale = new ArrayList<Jogl4DoomSurfaceListRenderer>();
    }

    /**
    Takes the REJECT matrix of a map, not selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public void setMap(DoomMap inMap, DoomMapMedia inMedia, Jogl4DoomImageRenderer inImages)
    {
        unselectAll();
        map = inMap;
        media = inMedia;
        images = inImages;
    }

    /**
    Selects the matrix without a cell
    */
    public void selectTable()
    {
        unselectAll();
        selected = map != null;
    }

    /**
    Selects the matrix with one of its cells; a pair that is not a cell (DoomSectorReachPair.isValid) selects the matrix
    alone
    @param from the sector where the monster is, the row of the cell
    @param to the sector of its target, the column of the cell
    */
    public void selectPair(int from, int to)
    {
        selectTable();
        if ( map == null || media == null || images == null || !DoomSectorReachPair.isValid(map, from, to) ) {
            return;
        }
        pair = new DoomSectorReachPair(map, from, to);
        final ArrayList<Integer> both = new ArrayList<Integer>();
        both.add(from);
        both.add(to);
        sectors = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.ofSectors(map, media, both), images);
        rest = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.withoutSectors(map, media, both), images);
    }

    public void unselectAll()
    {
        selected = false;
        pair = null;
        if ( sectors != null ) {
            stale.add(sectors);
        }
        if ( rest != null ) {
            stale.add(rest);
        }
        sectors = null;
        rest = null;
    }

    public boolean hasSelection()
    {
        return selected;
    }

    /**
    Whether a cell is what is selected, or the matrix alone with -1
    */
    public boolean isSelected(int from, int to)
    {
        if ( !selected ) {
            return false;
        }
        if ( pair == null ) {
            return from < 0 || to < 0;
        }
        return pair.getFrom() == from && pair.getTo() == to;
    }

    /**
    Whether a cell is chosen, so that this viewer draws the map
    */
    public boolean drawsTheMap()
    {
        return pair != null;
    }

    /**
    The chosen cell, or null
    */
    public DoomSectorReachPair getPair()
    {
        return pair;
    }

    /**
    Whether a wall of the two sectors scrolls
    */
    public boolean hasScrollingSurfaces()
    {
        return sectors != null && sectors.hasScrollingSurfaces();
    }

    /**
    Whether an image of the two sectors is animated
    */
    public boolean hasAnimatedImages()
    {
        return sectors != null && sectors.hasAnimatedImages();
    }

    /**
    Puts a camera over the two sectors of the chosen cell, or over the whole map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        if ( map == null || pair == null ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        double lowX = Double.POSITIVE_INFINITY;
        double lowY = Double.POSITIVE_INFINITY;
        double highX = Double.NEGATIVE_INFINITY;
        double highY = Double.NEGATIVE_INFINITY;
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            if ( !touches(i, pair.getFrom()) && !touches(i, pair.getTo()) ) {
                continue;
            }
            final DoomLine line = map.getLines().get(i);
            final int[] ends = {line.getStartVertex(), line.getEndVertex()};
            for ( int j = 0; j < ends.length; j++ ) {
                final Vector2Di point = map.getVertices().get(ends[j]);
                lowX = Math.min(lowX, point.x());
                lowY = Math.min(lowY, point.y());
                highX = Math.max(highX, point.x());
                highY = Math.max(highY, point.y());
            }
        }
        if ( lowX > highX ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(lowX - PAIR_MARGIN, lowY - PAIR_MARGIN, minimum.z()),
            new Vector3Dd(highX + PAIR_MARGIN, highY + PAIR_MARGIN, maximum.z()));
    }

    /**
    Whether a line of the map has a sector at one of its sides
    */
    private boolean touches(int line, int sector)
    {
        return map.getLineSector(line, 0) == sector || map.getLineSector(line, 1) == sector;
    }

    /**
    Draws the map with the two sectors of the chosen cell: first the sectors with their surfaces, so that the rest of
    the map, drawn as the configuration says, is hidden behind them and not over them. PRE: an OpenGL 4 context is
    current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public void drawMap(GL4 gl, Camera camera, RendererConfiguration quality, int tic)
    {
        releaseStale(gl);
        if ( sectors == null || rest == null ) {
            return;
        }
        sectors.draw(gl, camera, DoomMapSectorViewer.surfacesOf(quality), tic);
        rest.draw(gl, camera, quality, tic);
    }

    /**
    Draws the sight line of the chosen cell over everything that was drawn before, with the numbers of its sectors.
    PRE: an OpenGL 4 context is current.
    */
    public void draw(GL4 gl, Camera camera)
    {
        if ( pair == null ) {
            return;
        }
        gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        lineRenderer.drawOne(gl, camera, pair.getSightLine(), null, "");
    }

    /**
    Draws the rows of the chosen cell in the upper left corner of the view, or nothing. PRE: the OpenGL 4 viewport is
    the given one.
    */
    public void drawHud(GL4 gl, int viewportWidth, int viewportHeight)
    {
        if ( pair != null ) {
            pairRenderer.draw(gl, pair, viewportWidth, viewportHeight);
        }
    }

    private void releaseStale(GL4 gl)
    {
        for ( int i = 0; i < stale.size(); i++ ) {
            stale.get(i).release(gl);
        }
        stale.clear();
    }

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the matrix is current.
    */
    public void dispose(GL4 gl)
    {
        unselectAll();
        releaseStale(gl);
        lineRenderer.disposeGlResources(gl);
        pairRenderer.disposeGlResources(gl);
    }
}
