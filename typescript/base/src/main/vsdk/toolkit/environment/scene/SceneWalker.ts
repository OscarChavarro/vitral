import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { WalkCommand } from "./WalkCommand.js";

/**
The one who walks in a scene, one tic at a time: it moves with the commands of the tics (WalkCommand) by the rules
of its scene (the walls, the steps, the ground), and its eyes are where a camera looks from
(CameraControllerWalker). The z axis goes up.
*/
export abstract class SceneWalker {
    /// It walks: the tics move it
    public static readonly WALKING = 0;
    /// It walks no more (it left the map): no more tics, and the eyes stay
    public static readonly STOPPED = 1;
    /// It has nothing to stand on: the one who walks does not move, and the camera flies
    public static readonly NO_GROUND = 2;

    /**
    The tics of a second
    */
    public abstract getTicsPerSecond(): number;

    /**
    WALKING, STOPPED or NO_GROUND
    */
    public abstract getStatus(): number;

    /**
    Moves one tic with the command, while it is WALKING
    */
    public abstract tic(command: WalkCommand): void;

    /**
    Where the eyes are
    */
    public abstract getEyePosition(): Vector3Dd;

    /**
    Where the eyes look: radians around +z, 0 along +x
    */
    public abstract getYaw(): number;
}
