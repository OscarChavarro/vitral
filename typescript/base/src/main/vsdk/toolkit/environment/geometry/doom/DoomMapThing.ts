import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import { DoomMapThingType } from "./DoomMapThingType.js";

/**
A thing of a map of the Doom engine (a record of the THINGS lump): where it
starts, the angle it faces (degrees counterclockwise from +x, multiple of
45), its type (DoomEdNum) and its flags (the skills and the game modes it
appears in). The type is kept as it was read, so that a type no game knows is written back as it was;
getThingType names it (DoomMapThingType)
*/
export class DoomMapThing {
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

    /** The type of the thing among the types of DOOM and DOOM II, or DoomMapThingType.UNKNOWN */
    public getThingType(): DoomMapThingType {
        return DoomMapThingType.of(this.type);
    }

    public getFlags(): number {
        return this.flags;
    }
}
