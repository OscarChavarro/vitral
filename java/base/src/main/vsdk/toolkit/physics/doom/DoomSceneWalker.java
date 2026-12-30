package vsdk.toolkit.physics.doom;

import java.util.ArrayList;

import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.scene.SceneWalker;
import vsdk.toolkit.environment.scene.WalkCommand;

/**
The one who walks on a map of the Doom engine (DoomPlayerMotion): it starts at the start of the first player, the
commands move it in the units of the engine, and its eyes are the view of the player (viewz, with the bob of the
walk). Only the walk: the map does not change (its doors, lifts and switches stay as they are) and it never leaves
the map, so it is always WALKING. As the doors do not open, only the one sided lines stop it: it goes through the
lines with a sector behind them (a closed door, a secret door, a step of any height, a window) and walks on the
floor of the sector where it is (DoomMapCollision, through the two sided walls). The map does not say which
sectors are doors or secrets: that is in the specials of its lines, which each game reads its own way.
*/
public class DoomSceneWalker extends SceneWalker
{
    private final DoomMapDynamicState state;
    private final DoomMapCollision collision;
    private final DoomPlayerMotion motion;

    /**
    The one who walks on a map, at the start of the first player of its things
    */
    public DoomSceneWalker(DoomMap map, ArrayList<DoomMapThing> things)
    {
        state = new DoomMapDynamicState(map);
        collision = new DoomMapCollision(map, state, true);
        motion = startMotion(collision, map, things);
    }

    private static DoomPlayerMotion startMotion(DoomMapCollision collision, DoomMap map,
                                                ArrayList<DoomMapThing> things)
    {
        int[] x = new int[1];
        int[] y = new int[1];
        int[] angle = new int[1];
        DoomPlayerMotion.startOf(map, things, x, y, angle);
        return new DoomPlayerMotion(collision, x[0], y[0], angle[0]);
    }

    @Override
    public int getTicsPerSecond()
    {
        return DoomPlayerMotion.TICS_PER_SECOND;
    }

    @Override
    public int getStatus()
    {
        return WALKING;
    }

    @Override
    public void tic(WalkCommand command)
    {
        motion.tic(command);
    }

    /**
    The view of the player, in the units of the map
    */
    @Override
    public Vector3Dd getEyePosition()
    {
        final DoomBody body = motion.getBody();
        final double unit = (double)FRACUNIT;
        return new Vector3Dd(body.getX() / unit, body.getY() / unit, motion.getViewZ() / unit);
    }

    /**
    The angle of the player (an unsigned binary angle) in radians
    */
    @Override
    public double getYaw()
    {
        return (double)(motion.getBody().getAngle() & 0xFFFFFFFFL) * 2.0 * Math.acos(-1.0) / 4294967296.0;
    }

    public DoomPlayerMotion getMotion()
    {
        return motion;
    }
}
