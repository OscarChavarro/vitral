package vsdk.toolkit.render.jogl;

// Java classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory;
import vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs;
import vsdk.toolkit.physics.doom.DoomBody;
import vsdk.toolkit.physics.doom.DoomPlayerMotion;
import vsdk.toolkit.render.doom.DoomMapThingPainter;

/**
The JOGL 4 member of the family of the `DoomMapThingViewerRenderer`s (`Jogl4DoomMapThingViewerRenderer`,
`WebGLDoomMapThingViewerRenderer`, `OpenGL4DoomMapThingViewerRenderer`, `OpenGL1DoomMapThingViewerRenderer`).

The things of a map of the Doom engine in the scene of the map that a `DoomMapViewer` shows: the blocks of
`DoomMapThingPainter`, drawn with `Jogl4DoomMapThingRenderer`, standing on the floor of the sector of each thing and
facing its angle. It draws the things that are selected (all of them, one of them or none) and, when it is given one,
the player that walks on the map: a yellow arrow three times as long as the arrow of a start of a player, where the
player is and facing where it looks. A host that shows the scene from above (the free camera) draws them over it,
clearing the depth buffer first so that the walls and the ceilings do not hide them; at the eyes of the player they
are in the scene, behind the walls that are in front of them.
*/
public class Jogl4DoomMapThingViewerRenderer
{
    /// The length of the arrow of the player, in map units
    public static final double PLAYER_SIZE = 192.0;
    /// The length of the block of a thing, in map units
    public static final double THING_SIZE = 64.0;

    private final DoomMapThingPainter playerPainter;
    private final DoomMapThingPainter thingPainter;
    private ArrayList<DoomMapThing> things;
    /// The height of the floor under each thing
    private ArrayList<Integer> floors;
    /// The indexes of the selected things, in the order of the map
    private ArrayList<Integer> selected;

    public Jogl4DoomMapThingViewerRenderer()
    {
        playerPainter = new DoomMapThingPainter(PLAYER_SIZE);
        thingPainter = new DoomMapThingPainter(THING_SIZE);
        things = new ArrayList<DoomMapThing>();
        floors = new ArrayList<Integer>();
        selected = new ArrayList<Integer>();
    }

    /**
    Takes the things of a map, none of them selected
    */
    public void setMap(DoomMap map, ArrayList<DoomMapThing> inThings)
    {
        things = inThings;
        floors = new ArrayList<Integer>();
        for ( int i = 0; i < inThings.size(); i++ ) {
            floors.add(floorHeightAt(map, inThings.get(i).getPosition()));
        }
        selected = new ArrayList<Integer>();
    }

    /**
    The height of the floor of the sector where a point of a map is
    */
    public static int floorHeightAt(DoomMap map, Vector2Di point)
    {
        final int sector = map.getLeafSector(map.leafAt(point));
        if ( sector < 0 || sector >= map.getSectors().size() ) {
            return 0;
        }
        return map.getSectors().get(sector).getFloorHeight();
    }

    public void selectAllThings()
    {
        selected = new ArrayList<Integer>();
        for ( int i = 0; i < things.size(); i++ ) {
            selected.add(i);
        }
    }

    /**
    Selects only a thing, by its index among the things of the map; an index out of them selects none
    */
    public void selectThing(int index)
    {
        selected = new ArrayList<Integer>();
        if ( index >= 0 && index < things.size() ) {
            selected.add(index);
        }
    }

    public void unselectAllThings()
    {
        selected = new ArrayList<Integer>();
    }

    public int getSelectedThingCount()
    {
        return selected.size();
    }

    /**
    Draws the selected things and the player, if any. PRE: an OpenGL 4 context is current.
    @param player the player that walks on the map, or null to draw no arrow for it
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    public void draw(GL4 gl, Camera camera, DoomPlayerMotion player, boolean overTheScene)
    {
        if ( selected.isEmpty() && player == null ) {
            return;
        }
        if ( overTheScene ) {
            gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        }
        for ( int k = 0; k < selected.size(); k++ ) {
            final int index = selected.get(k);
            final DoomMapThing thing = things.get(index);
            Jogl4DoomMapThingRenderer.draw(gl, camera, thingPainter, thing.getThingType().getCategory(),
                thing.getPosition().x(), thing.getPosition().y(), floors.get(index),
                thing.getAngle() * Math.PI / 180.0);
        }
        if ( player != null ) {
            final DoomBody body = player.getBody();
            final double unit = (double)FixedPointDefs.FRACUNIT;
            // angle_t is unsigned, and a turn is 2^32 of its units
            final double angle = (double)(body.getAngle() & 0xFFFFFFFFL) * 2.0 * Math.PI / 4294967296.0;
            Jogl4DoomMapThingRenderer.draw(gl, camera, playerPainter, DoomMapThingCategory.PLAYER_START,
                body.getX() / unit, body.getY() / unit, body.getZ() / unit, angle);
        }
    }

    /**
    Releases the GPU objects of the blocks. PRE: the OpenGL context that drew them is current.
    */
    public void dispose(GL4 gl)
    {
        Jogl4DoomMapThingRenderer.release(gl);
    }
}
