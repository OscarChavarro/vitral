/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerDemoSelection`.

A demo selected in a viewer of the WAD files of the Doom engine: the name of
its lump and the command the user selected in it (DoomViewerElementPath).
*/
export class DoomViewerDemoSelection {
    private readonly lump: string;
    private readonly command: number;

    /**
    @param inLump the name of the lump of the demo, such as "DEMO1"
    @param inCommand the index of the selected command among the commands of
    the demo, or -1 when the demo is selected as a whole
    */
    public constructor(inLump: string, inCommand: number) {
        this.lump = inLump;
        this.command = inCommand;
    }

    public getLump(): string {
        return this.lump;
    }

    public getCommand(): number {
        return this.command;
    }
}
