/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSegmentSelection`.

Line segments of the BSP of a map (its segs) selected in a viewer of the WAD files of the Doom engine: the name of the
lump of the map and the line segment the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerLineSegmentSelection {
    private readonly lump: string;
    private readonly lineSegment: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSegment the index of the selected line segment among the line segments of the BSP of the map
    (DoomMap.getLineSegments), or -1 when all of them are selected
    */
    public constructor(inLump: string, inLineSegment: number) {
        this.lump = inLump;
        this.lineSegment = inLineSegment;
    }

    public getLump(): string {
        return this.lump;
    }

    public getLineSegment(): number {
        return this.lineSegment;
    }
}
