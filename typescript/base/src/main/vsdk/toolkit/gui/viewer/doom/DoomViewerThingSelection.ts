/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerThingSelection`.

Things of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
thing the user selected in it, or all of them (DoomViewerElementPath).
*/
export class DoomViewerThingSelection {
    private readonly lump: string;
    private readonly thing: number;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inThing the index of the selected thing among the things of the map, or -1 when all of them are selected
    */
    public constructor(inLump: string, inThing: number) {
        this.lump = inLump;
        this.thing = inThing;
    }

    public getLump(): string {
        return this.lump;
    }

    public getThing(): number {
        return this.thing;
    }
}
