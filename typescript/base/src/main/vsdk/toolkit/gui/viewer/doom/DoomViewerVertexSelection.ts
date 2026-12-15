/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerVertexSelection`.

Vertices of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
vertex the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerVertexSelection {
    private readonly lump: string;
    private readonly vertex: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inVertex the index of the selected vertex among the vertices of the map, or -1 when all of them are selected
    */
    public constructor(inLump: string, inVertex: number) {
        this.lump = inLump;
        this.vertex = inVertex;
    }

    public getLump(): string {
        return this.lump;
    }

    public getVertex(): number {
        return this.vertex;
    }
}
