/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerBlockGridSelection`.

The BLOCKMAP of a map selected in a viewer of the WAD files of the Doom engine
(DoomViewerElementPath): the name of the lump of the map and what the user
selected in it: the whole grid (block and list -1), the offset of a block,
or a list of lines, and maybe one of its words.
*/
export class DoomViewerBlockGridSelection {
    private readonly lump: string;
    private readonly block: number;
    private readonly list: number;
    private readonly word: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inBlock the block of the selected offset, or -1
    @param inList the index of the selected list, in the order of the lump, or -1
    @param inWord the index of the selected word of the list, from its head, or -1
    */
    public constructor(inLump: string, inBlock: number, inList: number, inWord: number) {
        this.lump = inLump;
        this.block = inBlock;
        this.list = inList;
        this.word = inWord;
    }

    public getLump(): string {
        return this.lump;
    }

    public getBlock(): number {
        return this.block;
    }

    public getList(): number {
        return this.list;
    }

    public getWord(): number {
        return this.word;
    }
}
