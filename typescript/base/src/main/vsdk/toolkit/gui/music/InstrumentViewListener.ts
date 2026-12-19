/**
Port of `vsdk.toolkit.gui.music.InstrumentViewListener`.

Who wants to know what the user chooses in an `InstrumentView`
*/
export interface InstrumentViewListener {
    /**
    The user chose an instrument or a part of it
    @param instrument its index in the view, the programs first and then the percussion
    @param element the one of the diagram, or InstrumentView.WHOLE_INSTRUMENT
    */
    instrumentPartPicked(instrument: number, element: number): void;
}
