package vsdk.toolkit.gui.viewer.doom;

import vsdk.toolkit.media.music.synthesis.FmInstrumentPart;

/**
What an element path names of the instruments of the FM synthesis of a WAD (the GENMIDI lump)
*/
public final class DoomViewerInstrumentSelection
{
    private final String lump;
    private final int instrument;
    private final FmInstrumentPart part;

    /**
    @param inInstrument the index of the instrument, the programs first and then the percussion, or -1 for the lump
    */
    public DoomViewerInstrumentSelection(String inLump, int inInstrument, FmInstrumentPart inPart)
    {
        lump = inLump;
        instrument = inInstrument;
        part = inPart;
    }

    public String getLump()
    {
        return lump;
    }

    public int getInstrument()
    {
        return instrument;
    }

    public FmInstrumentPart getPart()
    {
        return part;
    }
}
