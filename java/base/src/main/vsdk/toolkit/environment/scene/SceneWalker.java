package vsdk.toolkit.environment.scene;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The one who walks in a scene, one tic at a time: it moves with the commands of the tics (WalkCommand) by the rules
of its scene (the walls, the steps, the ground), and its eyes are where a camera looks from
(CameraControllerWalker). The z axis goes up.
*/
public abstract class SceneWalker
{
    /// It walks: the tics move it
    public static final int WALKING = 0;

    /// It walks no more (it left the map): no more tics, and the eyes stay
    public static final int STOPPED = 1;

    /// It has nothing to stand on: the one who walks does not move, and the camera flies
    public static final int NO_GROUND = 2;

    /**
    The tics of a second
    */
    public abstract int getTicsPerSecond();

    /**
    WALKING, STOPPED or NO_GROUND
    */
    public abstract int getStatus();

    /**
    Moves one tic with the command, while it is WALKING
    */
    public abstract void tic(WalkCommand command);

    /**
    Where the eyes are
    */
    public abstract Vector3Dd getEyePosition();

    /**
    Where the eyes look: radians around +z, 0 along +x
    */
    public abstract double getYaw();
}
