package vsdk.toolkit.media.music.synthesis;

/**
A voice of an `FmInstrument`: two operators, a modulator that moves the phase of
a carrier, which is the one heard (frequency modulation), or both heard at once
*/
public final class FmVoice
{
    /// The strongest feedback
    public static final int LAST_FEEDBACK = 7;

    private final FmOperator modulator;
    private final FmOperator carrier;
    private final int feedback;
    private final boolean additive;
    private final int keyOffset;

    /**
    @param inFeedback how much the modulator moves its own phase: 0 for nothing, and then twice in each step
    @param inAdditive whether both operators are heard, and the first one does not modulate the second one
    @param inKeyOffset the semitones from the key of the note to the one that sounds
    */
    public FmVoice(FmOperator inModulator, FmOperator inCarrier, int inFeedback, boolean inAdditive, int inKeyOffset)
    {
        modulator = inModulator;
        carrier = inCarrier;
        feedback = inFeedback;
        additive = inAdditive;
        keyOffset = inKeyOffset;
    }

    public FmOperator getModulator()
    {
        return modulator;
    }

    public FmOperator getCarrier()
    {
        return carrier;
    }

    public int getFeedback()
    {
        return feedback;
    }

    public boolean isAdditive()
    {
        return additive;
    }

    public int getKeyOffset()
    {
        return keyOffset;
    }
}
