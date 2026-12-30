import { Bounds2Di } from "../../mathCore/linealAlgebra/Bounds2Di.js";
import { DoomDirectedLine } from "../../environment/geometry/doom/DoomDirectedLine.js";

/**
A line of a map as the physics of the Doom engine sees it, in fixed point:
its line, its box, its direction (DoomPlanarGeometry.slopeOf), its flags
(DoomLine) and the sectors in front of it and behind it
*/
export class DoomWall {
    public static readonly NO_SECTOR = -1;

    private readonly line: DoomDirectedLine;
    private readonly box: Bounds2Di;
    private readonly slope: number;
    private readonly flags: number;
    private readonly frontSector: number;
    private readonly backSector: number;

    public constructor(
        inLine: DoomDirectedLine = new DoomDirectedLine(0, 0, 0, 0),
        inBox: Bounds2Di = new Bounds2Di(),
        inSlope = 0,
        inFlags = 0,
        inFrontSector = DoomWall.NO_SECTOR,
        inBackSector = DoomWall.NO_SECTOR,
    ) {
        this.line = inLine;
        this.box = inBox;
        this.slope = inSlope;
        this.flags = inFlags;
        this.frontSector = inFrontSector;
        this.backSector = inBackSector;
    }

    public getLine(): DoomDirectedLine {
        return this.line;
    }

    public getBox(): Bounds2Di {
        return this.box;
    }

    public getSlope(): number {
        return this.slope;
    }

    public getFlags(): number {
        return this.flags;
    }

    public getFrontSector(): number {
        return this.frontSector;
    }

    /**
    NO_SECTOR for a one sided line
    */
    public getBackSector(): number {
        return this.backSector;
    }
}
