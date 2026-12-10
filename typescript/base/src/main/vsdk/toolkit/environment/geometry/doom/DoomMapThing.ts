import { Vector2Di } from "../../../common/linealAlgebra/Vector2Di.js";

/**
A thing of a map of the Doom engine (a record of the THINGS lump): where it
starts, the angle it faces (degrees counterclockwise from +x, multiple of
45), its type (DoomEdNum) and its flags (the skills and the game modes it
appears in)
*/
export class DoomMapThing {
    // The type of the start of the first player
    public static readonly PLAYER_1_START = 1;
    // Where the teleports of the sector of the thing take the player
    public static readonly TELEPORT_DESTINATION = 14;

    private readonly position: Vector2Di;
    private readonly angle: number;
    private readonly type: number;
    private readonly flags: number;

    public constructor(inPosition: Vector2Di = new Vector2Di(), inAngle = 0, inType = 0, inFlags = 0) {
        this.position = inPosition;
        this.angle = inAngle;
        this.type = inType;
        this.flags = inFlags;
    }

    public getPosition(): Vector2Di {
        return this.position;
    }

    public getAngle(): number {
        return this.angle;
    }

    public getType(): number {
        return this.type;
    }

    public getFlags(): number {
        return this.flags;
    }
}
