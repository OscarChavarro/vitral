/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerMusicSelection`.

A music selected in a viewer of the WAD files of the Doom engine, and maybe one of its events (DoomViewerElementPath).
*/
export class DoomViewerMusicSelection {
    private readonly path: string;
    private readonly lump: string;
    private readonly event: number;

    /**
    @param inPath the element path of the lump, with its index when two lumps of the folder have the same name
    @param inLump the name of the lump, such as "D_E1M1"
    @param inEvent the index of the selected event among the events of the lump, or -1 when none is selected
    */
    public constructor(inPath: string, inLump: string, inEvent: number) {
        this.path = inPath;
        this.lump = inLump;
        this.event = inEvent;
    }

    public getPath(): string {
        return this.path;
    }

    public getLump(): string {
        return this.lump;
    }

    public getEvent(): number {
        return this.event;
    }
}
