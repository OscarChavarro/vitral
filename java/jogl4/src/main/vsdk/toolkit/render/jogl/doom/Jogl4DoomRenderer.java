package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4ChainedRenderer;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;

/**
Draws a map of the Doom engine with the OpenGL 4 renderers of VITRAL: the
surfaces of DoomMapSurfaces (floors, ceilings and the parts of the walls,
with the images placed as the engine places them), as a state of the map
(DoomMapDynamicState) says they are now. The x and y of the map are those of the
world and its heights are z, in map units.

It is a link of a chain of renderers (Jogl4ChainedRenderer) that is a
chain itself: the walls (Jogl4DoomWallRenderer), then the floors
(Jogl4DoomFloorRenderer), the ceilings (Jogl4DoomCeilingRenderer), which
share the images of the map (Jogl4DoomImageRenderer), and last the outlines
of the walls of some lines (Jogl4DoomWallOutlineRenderer), always drawn. From above, the
floors show through the ceilings, as the backs of the surfaces are not drawn.
Release its GPU copies (release, through the chain) with the OpenGL context
current before dropping it.
*/
public class Jogl4DoomRenderer extends Jogl4ChainedRenderer
{
    // The color of the outlines of the walls
    public static final ColorRgb OUTLINE_COLOR = new ColorRgb(1.0, 0.8, 0.0);

    private final DoomBspLeafPolygons polygons;
    private final Jogl4DoomImageRenderer images;
    // The links, from the last one
    private final Jogl4DoomWallOutlineRenderer outlines;
    private final Jogl4DoomCeilingRenderer ceilings;
    private final Jogl4DoomFloorRenderer floors;
    private final Jogl4DoomWallRenderer walls;
    private Vector3Dd minimum;
    private Vector3Dd maximum;

    /**
    The renderer of a map, its media and a state of it, with a mesh group of its own for each sector that may
    move (the flags of movable, as the specials of a game say) and the outlines of the walls of the lines whose
    flag is true (as the secret doors of a game), followed by a next link (or null)
    */
    public Jogl4DoomRenderer(DoomMap inMap, DoomMapMedia inMedia, DoomMapDynamicState inState,
                             ArrayList<Boolean> movable, ArrayList<Boolean> outlined, Jogl4ChainedRenderer inNext)
    {
        super(inNext);
        polygons = new DoomBspLeafPolygons(inMap);
        images = new Jogl4DoomImageRenderer(inMedia);
        outlines = new Jogl4DoomWallOutlineRenderer(inMap, inMedia, inState, polygons, outlined, OUTLINE_COLOR,
            null);
        ceilings = new Jogl4DoomCeilingRenderer(inMap, inMedia, inState, polygons, images, movable, outlines);
        floors = new Jogl4DoomFloorRenderer(inMap, inMedia, inState, polygons, images, movable, ceilings);
        walls = new Jogl4DoomWallRenderer(inMap, inMedia, inState, polygons, images, movable, floors);
        minimum = new Vector3Dd();
        maximum = new Vector3Dd();
        measure(inMap);
    }

    private void measure(DoomMap map)
    {
        final ArrayList<Vector2Di> vertices = map.getVertices();
        final ArrayList<DoomSector> sectors = map.getSectors();
        if ( vertices.size() == 0 || sectors.size() == 0 ) {
            return;
        }
        double low = sectors.get(0).getFloorHeight();
        double high = sectors.get(0).getCeilingHeight();
        for ( int i = 1; i < sectors.size(); i++ ) {
            low = sectors.get(i).getFloorHeight() < low ? sectors.get(i).getFloorHeight() : low;
            high = sectors.get(i).getCeilingHeight() > high ? sectors.get(i).getCeilingHeight() : high;
        }
        minimum = new Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), low);
        maximum = new Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), high);
        for ( int i = 1; i < vertices.size(); i++ ) {
            final Vector2Di vertex = vertices.get(i);
            minimum = new Vector3Dd(vertex.x() < minimum.x() ? vertex.x() : minimum.x(),
                vertex.y() < minimum.y() ? vertex.y() : minimum.y(), low);
            maximum = new Vector3Dd(vertex.x() > maximum.x() ? vertex.x() : maximum.x(),
                vertex.y() > maximum.y() ? vertex.y() : maximum.y(), high);
        }
    }

    /**
    The corners of the box of the vertices of the map, from the lowest floor to the highest ceiling, as it started
    */
    public Vector3Dd getMinimum()
    {
        return minimum;
    }

    public Vector3Dd getMaximum()
    {
        return maximum;
    }

    /**
    Draws the animated images and the walls that scroll as they are at a tic, from 0
    */
    public void setAnimationTic(int tic)
    {
        walls.setAnimationTic(tic);
        floors.setAnimationTic(tic);
        ceilings.setAnimationTic(tic);
    }

    /**
    Whether some wall scrolls, so that each tic is drawn in another way
    */
    public boolean hasScrollingWalls()
    {
        return walls.hasScrollingSurfaces();
    }

    public Jogl4DoomImageRenderer getImages()
    {
        return images;
    }

    public int getTriangleCount()
    {
        return walls.getTriangleCount() + floors.getTriangleCount() + ceilings.getTriangleCount();
    }

    /**
    The walls pass the request to the floors, these to the ceilings, and these to the outlines
    */
    @Override
    protected void drawElements(GL4 gl, Camera camera, RendererConfiguration quality)
    {
        walls.draw(gl, camera, quality);
    }

    @Override
    protected void releaseElements(GL4 gl)
    {
        walls.release(gl);
    }

    /**
    Releases the GPU copies of the images, the meshes kept by VITRAL (as the ones of the sky) and the programs
    shared by all the renderers. PRE: the OpenGL context that drew them is current.
    */
    public static void dispose(GL4 gl)
    {
        // The meshes of the sky and the programs shared with them
        Jogl4GeometryRenderer.dispose(gl);
        Jogl4ImageRenderer.dispose(gl);
    }
}
