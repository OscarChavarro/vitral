package vsdk.toolkit.media.music.synthesis;

/**
Where the sound of an operator is in its `FmEnvelope`
*/
public enum FmEnvelopeStage
{
    ATTACK,
    DECAY,
    SUSTAIN,
    RELEASE,
    /** It is not heard */
    OFF
}
