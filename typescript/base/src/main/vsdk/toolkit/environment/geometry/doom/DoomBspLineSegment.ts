/**
A record of the SEGS lump: the part of a line that bounds a leaf of
the BSP. The angle is the binary angle of the direction from the start to
the end vertex, in the 16 bits of the lump (0x4000 is 90 degrees); the
offset is the distance, in map units, from the start of the side of the
line to the start of the line segment.
*/
export class DoomBspLineSegment {
    private readonly startVertex: number;
    private readonly endVertex: number;
    private readonly angle: number;
    private readonly line: number;
    private readonly side: number;
    private readonly offset: number;

    public constructor(inStartVertex = 0, inEndVertex = 0, inAngle = 0, inLine = 0, inSide = 0, inOffset = 0) {
        this.startVertex = inStartVertex;
        this.endVertex = inEndVertex;
        this.angle = inAngle;
        this.line = inLine;
        this.side = inSide;
        this.offset = inOffset;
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

    public getAngle(): number {
        return this.angle;
    }

    /**
    Index in DoomMap.getLines()
    */
    public getLine(): number {
        return this.line;
    }

    /**
    0 when the seg runs along the front side of its line, 1 along the back side
    */
    public getSide(): number {
        return this.side;
    }

    public getOffset(): number {
        return this.offset;
    }
}
