/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerColorMapSelection`.

A light map of a lump of light maps (COLORMAP), as `DoomViewerElementPath`
gives it.
*/
export class DoomViewerColorMapSelection {
    private readonly lump: string;
    private readonly map: number;

    /**
    @param lump the name of the lump, such as `"COLORMAP"`
    @param map the index of the map in the lump
    */
    public constructor(lump: string, map: number) {
        this.lump = lump;
        this.map = map;
    }

    public getLump(): string {
        return this.lump;
    }

    public getMap(): number {
        return this.map;
    }

    /** @return the name of the map, such as `"colorMap[0]"` */
    public getMapName(): string {
        return `colorMap[${this.map}]`;
    }
}
