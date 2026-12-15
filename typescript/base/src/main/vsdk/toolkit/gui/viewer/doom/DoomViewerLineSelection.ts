/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerLineSelection`.

Lines of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
line the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerLineSelection {
    private readonly lump: string;
    private readonly line: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLine the index of the selected line among the lines of the map, or -1 when all of them are selected
    */
    public constructor(inLump: string, inLine: number) {
        this.lump = inLump;
        this.line = inLine;
    }

    public getLump(): string {
        return this.lump;
    }

    public getLine(): number {
        return this.line;
    }
}
