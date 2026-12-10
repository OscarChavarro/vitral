package vsdk.toolkit.media.music;

/**
An instrument of the OPL music of DMX: one or two voices, the flags that choose how they play, and its name
*/
public class DmxInstrument
{
    /// The flag of the instruments that always play the same note (most of the percussion)
    public static final int FIXED_NOTE = 0x0001;
    /// The flag of the instruments that play their two voices
    public static final int DOUBLE_VOICE = 0x0004;

    private final int flags;
    private final int fineTuning;
    private final int fixedNote;
    private final DmxOplVoice firstVoice;
    private final DmxOplVoice secondVoice;
    private final String name;

    /**
    A silent instrument without a name, for the lists
    */
    public DmxInstrument()
    {
        this(0, 0, 0, new DmxOplVoice(), new DmxOplVoice(), "");
    }

    public DmxInstrument(int inFlags, int inFineTuning, int inFixedNote, DmxOplVoice inFirstVoice,
                         DmxOplVoice inSecondVoice, String inName)
    {
        flags = inFlags;
        fineTuning = inFineTuning;
        fixedNote = inFixedNote;
        firstVoice = inFirstVoice;
        secondVoice = inSecondVoice;
        name = inName;
    }

    public int getFlags()
    {
        return flags;
    }

    public boolean isFixedNote()
    {
        return (flags & FIXED_NOTE) != 0;
    }

    public boolean isDoubleVoice()
    {
        return (flags & DOUBLE_VOICE) != 0;
    }

    /**
    The tuning of the second voice: 128 is the same pitch as the first one
    */
    public int getFineTuning()
    {
        return fineTuning;
    }

    /**
    The note of an instrument with FIXED_NOTE
    */
    public int getFixedNote()
    {
        return fixedNote;
    }

    public DmxOplVoice getFirstVoice()
    {
        return firstVoice;
    }

    /**
    The voice played too by an instrument with DOUBLE_VOICE
    */
    public DmxOplVoice getSecondVoice()
    {
        return secondVoice;
    }

    public String getName()
    {
        return name;
    }
}
