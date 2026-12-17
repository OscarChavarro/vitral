/**
A record of the SSECTORS lump: a convex leaf of the BSP, bounded by
consecutive line segments of the SEGS lump.
*/
export class DoomBspLeaf {
    private readonly lineSegmentCount: number;
    private readonly firstLineSegment: number;

    public constructor(inLineSegmentCount: number, inFirstLineSegment: number) {
        this.lineSegmentCount = inLineSegmentCount;
        this.firstLineSegment = inFirstLineSegment;
    }

    public getLineSegmentCount(): number {
        return this.lineSegmentCount;
    }

    /**
    Index in DoomMap.getLineSegments()
    */
    public getFirstLineSegment(): number {
        return this.firstLineSegment;
    }
}
