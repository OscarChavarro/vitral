package vsdk.toolkit.io.music.doom;

import java.util.ArrayList;

/**
The header of a music lump of the Doom engine (MUS): where its score is in
the lump, how many channels it uses, and the instruments that it plays, so
that a program loads only those. An instrument is a program of General MIDI,
from 0 to 127, or 100 plus the key of a percussion one (135 to 181).
*/
public class MusHeader
{
    /// What is added to the key of a percussion instrument
    public static final int PERCUSSION_OFFSET = 100;
    public static final int FIRST_PERCUSSION_INSTRUMENT = 128;

    private final int scoreLength;
    private final int scoreStart;
    private final int primaryChannels;
    private final int secondaryChannels;
    private final ArrayList<Integer> instruments;

    public MusHeader(int inScoreLength, int inScoreStart, int inPrimaryChannels, int inSecondaryChannels,
                     ArrayList<Integer> inInstruments)
    {
        scoreLength = inScoreLength;
        scoreStart = inScoreStart;
        primaryChannels = inPrimaryChannels;
        secondaryChannels = inSecondaryChannels;
        instruments = new ArrayList<Integer>(inInstruments);
    }

    /**
    The bytes of the score
    */
    public int getScoreLength()
    {
        return scoreLength;
    }

    /**
    The byte of the lump where the score starts
    */
    public int getScoreStart()
    {
        return scoreStart;
    }

    /**
    The channels used from 0 on, without the percussion one
    */
    public int getPrimaryChannels()
    {
        return primaryChannels;
    }

    /**
    The channels used from 10 on
    */
    public int getSecondaryChannels()
    {
        return secondaryChannels;
    }

    public int getInstrumentCount()
    {
        return instruments.size();
    }

    public int getInstrument(int index)
    {
        return instruments.get(index);
    }
}
