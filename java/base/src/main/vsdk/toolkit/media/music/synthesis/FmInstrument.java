package vsdk.toolkit.media.music.synthesis;

/**
An instrument of an `FmInstrumentBank`: one or two voices that play each note,
and its name. It is what the cards with a chip of FM synthesis (the OPL family:
Adlib, Sound Blaster...) played in the games of their time; each game keeps its
instruments in a format of its own, which its reader turns into this.
*/
public final class FmInstrument
{
    /// The fixed key of the instruments that play the key of the note
    public static final int NO_FIXED_KEY = -1;

    private final String name;
    private final int fixedKey;
    private final FmVoice firstVoice;
    private final FmVoice secondVoice;
    private final boolean doubleVoice;
    private final double detune;

    /**
    @param inFixedKey the key that it plays whatever the one of the note is, as the percussion, or NO_FIXED_KEY
    @param inDoubleVoice whether the second voice plays too
    @param inDetune the semitones from the first voice to the second one, a part of one to make the sound thicker
    */
    public FmInstrument(String inName, int inFixedKey, FmVoice inFirstVoice, FmVoice inSecondVoice,
                        boolean inDoubleVoice, double inDetune)
    {
        name = inName;
        fixedKey = inFixedKey;
        firstVoice = inFirstVoice;
        secondVoice = inSecondVoice;
        doubleVoice = inDoubleVoice;
        detune = inDetune;
    }

    public String getName()
    {
        return name;
    }

    public boolean hasFixedKey()
    {
        return fixedKey != NO_FIXED_KEY;
    }

    public int getFixedKey()
    {
        return fixedKey;
    }

    public FmVoice getFirstVoice()
    {
        return firstVoice;
    }

    public FmVoice getSecondVoice()
    {
        return secondVoice;
    }

    /**
    @param index 0 for the first voice and 1 for the second one
    */
    public FmVoice getVoice(int index)
    {
        return index == 0 ? firstVoice : secondVoice;
    }

    public boolean isDoubleVoice()
    {
        return doubleVoice;
    }

    public double getDetune()
    {
        return detune;
    }
}
