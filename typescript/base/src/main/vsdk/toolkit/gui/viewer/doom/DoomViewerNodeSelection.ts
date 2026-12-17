/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerNodeSelection`.

Nodes of the BSP of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the node the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerNodeSelection {
    private readonly lump: string;
    private readonly node: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inNode the index of the selected node among the nodes of the BSP of the map, or -1 when all of them are selected
    */
    public constructor(inLump: string, inNode: number) {
        this.lump = inLump;
        this.node = inNode;
    }

    public getLump(): string {
        return this.lump;
    }

    public getNode(): number {
        return this.node;
    }
}
