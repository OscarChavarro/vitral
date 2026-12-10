package vsdk.toolkit.media.music;

import java.util.ArrayList;

/**
The instruments of the OPL music of DMX (the GENMIDI lump): the 128 of the General MIDI programs, then the 47
percussion instruments of the notes 35 to 81 of the MIDI channel 10
*/
public class DmxInstrumentBank
{
    public static final int PROGRAMS = 128;
    public static final int PERCUSSIONS = 47;
    /// The note of the first percussion instrument
    public static final int FIRST_PERCUSSION_NOTE = 35;

    private final ArrayList<DmxInstrument> instruments;

    /**
    instruments has the PROGRAMS instruments, then the PERCUSSIONS ones
    */
    public DmxInstrumentBank(ArrayList<DmxInstrument> inInstruments)
    {
        instruments = new ArrayList<DmxInstrument>(inInstruments);
    }

    public int getCount()
    {
        return instruments.size();
    }

    public DmxInstrument getInstrument(int index)
    {
        return instruments.get(index);
    }

    /**
    The instrument of a General MIDI program, from 0 to PROGRAMS - 1
    */
    public DmxInstrument getProgram(int program)
    {
        return instruments.get(program);
    }

    /**
    Whether a note of the channel 10 has an instrument
    */
    public boolean hasPercussion(int note)
    {
        return note >= FIRST_PERCUSSION_NOTE && note < FIRST_PERCUSSION_NOTE + PERCUSSIONS;
    }

    /**
    The instrument of a note of the channel 10 that hasPercussion
    */
    public DmxInstrument getPercussion(int note)
    {
        return instruments.get(PROGRAMS + note - FIRST_PERCUSSION_NOTE);
    }
}
