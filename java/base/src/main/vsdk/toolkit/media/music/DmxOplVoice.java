package vsdk.toolkit.media.music;

/**
A voice of an instrument of DMX: the two operators of a channel of the OPL chip, the feedback and connection of the
channel, and the offset of its notes
*/
public class DmxOplVoice
{
    private final DmxOplOperator modulator;
    private final int feedback;
    private final DmxOplOperator carrier;
    private final int baseNoteOffset;

    /**
    A silent voice, for the lists
    */
    public DmxOplVoice()
    {
        this(new DmxOplOperator(), 0, new DmxOplOperator(), 0);
    }

    public DmxOplVoice(DmxOplOperator inModulator, int inFeedback, DmxOplOperator inCarrier, int inBaseNoteOffset)
    {
        modulator = inModulator;
        feedback = inFeedback;
        carrier = inCarrier;
        baseNoteOffset = inBaseNoteOffset;
    }

    public DmxOplOperator getModulator()
    {
        return modulator;
    }

    /**
    The register 0xC0 of the channel: the feedback and the connection of the operators
    */
    public int getFeedback()
    {
        return feedback;
    }

    public DmxOplOperator getCarrier()
    {
        return carrier;
    }

    /**
    The semitones added to the notes played with the voice (signed)
    */
    public int getBaseNoteOffset()
    {
        return baseNoteOffset;
    }
}
