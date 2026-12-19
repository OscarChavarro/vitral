import type { FmInstrumentPart } from "../../../media/music/synthesis/FmInstrumentPart.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerInstrumentSelection`.

What an element path names of the instruments of the FM synthesis of a WAD (the GENMIDI lump)
*/
export class DoomViewerInstrumentSelection {
    private readonly lump: string;
    private readonly instrument: number;
    private readonly part: FmInstrumentPart;

    /**
    @param inInstrument the index of the instrument, the programs first and then the percussion, or -1 for the lump
    */
    public constructor(inLump: string, inInstrument: number, inPart: FmInstrumentPart) {
        this.lump = inLump;
        this.instrument = inInstrument;
        this.part = inPart;
    }

    public getLump(): string {
        return this.lump;
    }

    public getInstrument(): number {
        return this.instrument;
    }

    public getPart(): FmInstrumentPart {
        return this.part;
    }
}
