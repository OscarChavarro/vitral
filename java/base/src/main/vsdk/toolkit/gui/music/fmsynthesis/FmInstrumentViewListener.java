package vsdk.toolkit.gui.music.fmsynthesis;

import vsdk.toolkit.media.music.synthesis.FmInstrumentPart;

/**
Who wants to know what the user chooses in an `FmInstrumentView`
*/
public interface FmInstrumentViewListener
{
    /**
    The user chose an instrument or a part of it
    @param instrument its index in the bank, the programs first and then the percussion
    */
    void instrumentPartPicked(int instrument, FmInstrumentPart part);
}
