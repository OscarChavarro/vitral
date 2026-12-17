/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerLeafSelection`.

Leaves of the BSP of a map (its sub sectors) selected in a viewer of the WAD files of the Doom engine: the name of the
lump of the map and the leaf the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerLeafSelection {
    private readonly lump: string;
    private readonly leaf: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLeaf the index of the selected leaf among the leaves of the BSP of the map (DoomMap.getLeaves), or -1 when
    all of them are selected
    */
    public constructor(inLump: string, inLeaf: number) {
        this.lump = inLump;
        this.leaf = inLeaf;
    }

    public getLump(): string {
        return this.lump;
    }

    public getLeaf(): number {
        return this.leaf;
    }
}
