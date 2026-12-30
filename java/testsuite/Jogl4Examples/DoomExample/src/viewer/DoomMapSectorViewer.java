package viewer;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.gui.viewer.doom.DoomMapWallPicker;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomSurfaceListRenderer;

/**
Java port of the `DoomMapSectorViewer` of the TypeScript WebGL port.

The sectors of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows. With one sector selected it
draws the map itself, in two parts: the sector with its surfaces (its floor, its ceiling and the walls that face it,
`DoomMapSurfaces.ofSector`) with their images and without wires, whatever the configuration of the viewer says, and the
rest of the map (`DoomMapSurfaces.withoutSector`) as the configuration says, which in the plan view of the sectors is
only its wires. With all of them selected it draws nothing, and the viewer draws its map as the configuration says.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map or the selected
sector with what is around it, and `pick` finds the sector of the surface under the pointer (`DoomMapWallPicker`), in the
plan view and at the eyes of the player.
*/
public class DoomMapSectorViewer
{
    /// The distance from a sector to the side of the box that the view frames, in map units
    public static final double SECTOR_MARGIN = 256.0;
    private static final int NONE = -2;
    private static final int ALL = -1;

    private DoomMap map;
    private DoomMapMedia media;
    private Jogl4DoomImageRenderer images;
    private int selected;
    /// The surfaces of the selected sector, and those of the rest of the map, or null
    private Jogl4DoomSurfaceListRenderer sector;
    private Jogl4DoomSurfaceListRenderer rest;
    /// The renderers of a selection before, whose GPU copies are released with the next frame
    private final ArrayList<Jogl4DoomSurfaceListRenderer> stale;

    public DoomMapSectorViewer()
    {
        map = null;
        media = null;
        images = null;
        selected = NONE;
        sector = null;
        rest = null;
        stale = new ArrayList<Jogl4DoomSurfaceListRenderer>();
    }

    /**
    Takes the sectors of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public void setMap(DoomMap inMap, DoomMapMedia inMedia, Jogl4DoomImageRenderer inImages)
    {
        unselectAll();
        map = inMap;
        media = inMedia;
        images = inImages;
    }

    public void selectAllSectors()
    {
        unselectAll();
        selected = ALL;
    }

    /**
    Selects only a sector, by its index among the sectors of the map; an index out of them selects none
    */
    public void selectSector(int index)
    {
        unselectAll();
        if ( map == null || media == null || images == null || index < 0 ) {
            return;
        }
        if ( index >= map.getSectors().size() ) {
            return;
        }
        selected = index;
        sector = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.ofSector(map, media, index), images);
        rest = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.withoutSector(map, media, index), images);
    }

    public void unselectAll()
    {
        selected = NONE;
        if ( sector != null ) {
            stale.add(sector);
        }
        if ( rest != null ) {
            stale.add(rest);
        }
        sector = null;
        rest = null;
    }

    public boolean hasSelection()
    {
        return selected != NONE;
    }

    /**
    Whether one sector is selected, so that this viewer draws the map
    */
    public boolean drawsTheMap()
    {
        return selected >= 0;
    }

    /**
    The selected sector, when there is only one, or null
    */
    public DoomSector getSelectedSector()
    {
        return map == null || selected < 0 ? null : map.getSectors().get(selected);
    }

    /**
    Whether a sector, or all of them with -1, is what is selected
    */
    public boolean isSelected(int inSector)
    {
        return hasSelection() && selected == (inSector < 0 ? ALL : inSector);
    }

    /**
    Whether a wall of the selected sector scrolls
    */
    public boolean hasScrollingSurfaces()
    {
        return sector != null && sector.hasScrollingSurfaces();
    }

    /**
    Whether an image of the selected sector is animated
    */
    public boolean hasAnimatedImages()
    {
        return sector != null && sector.hasAnimatedImages();
    }

    /**
    The sector of the surface under the pointer, in any view of the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the sector among the sectors of the map, or -1 when there is none
    */
    public int pick(Camera camera, double x, double y)
    {
        if ( map == null || media == null ) {
            return -1;
        }
        return new DoomMapWallPicker(map, media).pickSector(camera, x, y);
    }

    /**
    Puts a camera over the selected sectors, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        if ( selected < 0 || map == null ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        Vector3Dd low = null;
        Vector3Dd high = null;
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            if ( map.getLineSector(i, 0) != selected && map.getLineSector(i, 1) != selected ) {
                continue;
            }
            final int[] ends = {line.getStartVertex(), line.getEndVertex()};
            for ( int j = 0; j < ends.length; j++ ) {
                final Vector2Di point = map.getVertices().get(ends[j]);
                low = new Vector3Dd(Math.min(low == null ? point.x() : low.x(), point.x()),
                    Math.min(low == null ? point.y() : low.y(), point.y()), minimum.z());
                high = new Vector3Dd(Math.max(high == null ? point.x() : high.x(), point.x()),
                    Math.max(high == null ? point.y() : high.y(), point.y()), maximum.z());
            }
        }
        if ( low == null || high == null ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(low.x() - SECTOR_MARGIN, low.y() - SECTOR_MARGIN, low.z()),
            new Vector3Dd(high.x() + SECTOR_MARGIN, high.y() + SECTOR_MARGIN, high.z()));
    }

    /**
    Draws the map with its selected sector: first the sector with its surfaces, so that the rest of the map, drawn as
    the configuration says, is hidden behind it and not over it. PRE: an OpenGL 4 context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public void draw(GL4 gl, Camera camera, RendererConfiguration quality, int tic)
    {
        releaseStale(gl);
        if ( sector == null || rest == null ) {
            return;
        }
        sector.draw(gl, camera, surfacesOf(quality), tic);
        rest.draw(gl, camera, quality, tic);
    }

    /**
    The configuration of a sector alone: the one of the viewer, with its surfaces and nothing else, which the viewer of
    the REJECT matrix also gives to its two sectors
    */
    public static RendererConfiguration surfacesOf(RendererConfiguration quality)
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
    Releases the GPU objects. PRE: the OpenGL context that drew the sectors is current.
    */
    public void dispose(GL4 gl)
    {
        unselectAll();
        releaseStale(gl);
    }
}
