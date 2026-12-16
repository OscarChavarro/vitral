/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerSectorSelection`.

Sectors of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the sector the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerSectorSelection {
    private readonly lump: string;
    private readonly sector: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inSector the index of the selected sector among the sectors of the map, or -1 when all of them are selected
    */
    public constructor(inLump: string, inSector: number) {
        this.lump = inLump;
        this.sector = inSector;
    }

    public getLump(): string {
        return this.lump;
    }

    public getSector(): number {
        return this.sector;
    }
}
