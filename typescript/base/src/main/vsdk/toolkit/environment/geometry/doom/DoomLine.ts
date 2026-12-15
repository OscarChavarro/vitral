import type { DoomLineFlag } from "./DoomLineFlag.js";
import { DoomLineSideIndex } from "./DoomLineSideIndex.js";

/**
A record of the LINEDEFS lump of Doom, Heretic and Strife: a wall between
two vertices, with a side towards each sector it separates. The flags, the
special and the tag are kept as numbers; each game gives them a meaning. The
flags that the engine uses are those of DoomLineFlag.
*/
export class DoomLine {
    private readonly startVertex: number;
    private readonly endVertex: number;
    private readonly flags: number;
    private readonly special: number;
    private readonly tag: number;
    private readonly frontSide: number;
    private readonly backSide: number;

    public constructor(
        inStartVertex = 0,
        inEndVertex = 0,
        inFlags = 0,
        inSpecial = 0,
        inTag = 0,
        inFrontSide = DoomLineSideIndex.NO_SIDE.getIndex(),
        inBackSide = DoomLineSideIndex.NO_SIDE.getIndex(),
    ) {
        this.startVertex = inStartVertex;
        this.endVertex = inEndVertex;
        this.flags = inFlags;
        this.special = inSpecial;
        this.tag = inTag;
        this.frontSide = inFrontSide;
        this.backSide = inBackSide;
    }

    /**
    Indices in DoomMap.getVertices()
    */
    public getStartVertex(): number {
        return this.startVertex;
    }

    public getEndVertex(): number {
        return this.endVertex;
    }

    public getFlags(): number {
        return this.flags;
    }

    public hasFlag(flag: DoomLineFlag): boolean {
        return flag.isIn(this.flags);
    }

    public getSpecial(): number {
        return this.special;
    }

    public getTag(): number {
        return this.tag;
    }

    /**
    Indices in DoomMap.getLineSides(), or DoomLineSideIndex.NO_SIDE
    */
    public getFrontSide(): number {
        return this.frontSide;
    }

    public getBackSide(): number {
        return this.backSide;
    }

    /**
    The front side (0) or the back side (1)
    */
    public getSide(side: number): number {
        return side === 0 ? this.frontSide : this.backSide;
    }

    public hasFrontSide(): boolean {
        return this.frontSide !== DoomLineSideIndex.NO_SIDE.getIndex();
    }

    public hasBackSide(): boolean {
        return this.backSide !== DoomLineSideIndex.NO_SIDE.getIndex();
    }

    /**
    Whether it has its front side (0) or its back side (1)
    */
    public hasSide(side: number): boolean {
        return side === 0 ? this.hasFrontSide() : this.hasBackSide();
    }
}
