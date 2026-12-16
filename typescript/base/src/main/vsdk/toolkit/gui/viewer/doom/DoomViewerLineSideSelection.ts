/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSideSelection`.

Sides of the lines of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the side the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerLineSideSelection {
    private readonly lump: string;
    private readonly lineSide: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSide the index of the selected side among the sides of the map, or -1 when all of them are selected
    */
    public constructor(inLump: string, inLineSide: number) {
        this.lump = inLump;
        this.lineSide = inLineSide;
    }

    public getLump(): string {
        return this.lump;
    }

    public getLineSide(): number {
        return this.lineSide;
    }
}
