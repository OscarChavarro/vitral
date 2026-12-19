import type { FmInstrumentPart } from "../../../media/music/synthesis/FmInstrumentPart.js";

/**
Port of `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewListener`.

Who wants to know what the user chooses in an `FmInstrumentView`
*/
export interface FmInstrumentViewListener {
    /**
    The user chose an instrument or a part of it
    @param instrument its index in the bank, the programs first and then the percussion
    */
    instrumentPartPicked(instrument: number, part: FmInstrumentPart): void;
}
