/**
A record of the LINEDEFS lump of Doom, Heretic and Strife: a wall between
two vertices, with a side towards each sector it separates. The flags, the
special and the tag are kept as numbers; each game gives them a meaning.
*/
export class DoomLine {
    // The side number of a line without that side
    public static readonly NO_SIDE = -1;
    // Flags of a line: it blocks the moves, it blocks the moves of the
    // monsters, it has two sides, its upper texture hangs from the ceiling of
    // its front sector, its lower texture (or its middle texture) is placed
    // from the bottom, and the automap shows it as a wall of one side (the
    // secret doors, ML_SECRET)
    public static readonly BLOCKS = 1;
    public static readonly BLOCKS_MONSTERS = 2;
    public static readonly TWO_SIDED = 4;
    public static readonly UPPER_TEXTURE_UNPEGGED = 8;
    public static readonly LOWER_TEXTURE_UNPEGGED = 16;
    public static readonly SECRET = 32;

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
        inFrontSide = DoomLine.NO_SIDE,
        inBackSide = DoomLine.NO_SIDE,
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

    public getSpecial(): number {
        return this.special;
    }

    public getTag(): number {
        return this.tag;
    }

    /**
    Indices in DoomMap.getLineSides(), or NO_SIDE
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
}
