package vsdk.toolkit.media.music.synthesis;

/**
An operator of an `FmVoice`: a wave of a frequency that depends on the one of
the note, under an envelope
*/
public final class FmOperator
{
    private final FmEnvelope envelope;
    private final FmWaveform waveform;
    private final double frequencyFactor;
    private final double level;
    private final double levelScaling;
    private final boolean tremolo;
    private final boolean vibrato;

    /**
    @param inFrequencyFactor the times of the frequency of the note
    @param inLevel in decibels under the maximum
    @param inLevelScaling the decibels lost in each octave, so that the high notes are softer
    @param inTremolo whether its level trembles
    @param inVibrato whether its pitch does
    */
    public FmOperator(FmEnvelope inEnvelope, FmWaveform inWaveform, double inFrequencyFactor, double inLevel,
                      double inLevelScaling, boolean inTremolo, boolean inVibrato)
    {
        envelope = inEnvelope;
        waveform = inWaveform;
        frequencyFactor = inFrequencyFactor;
        level = inLevel;
        levelScaling = inLevelScaling;
        tremolo = inTremolo;
        vibrato = inVibrato;
    }

    public FmEnvelope getEnvelope()
    {
        return envelope;
    }

    public FmWaveform getWaveform()
    {
        return waveform;
    }

    public double getFrequencyFactor()
    {
        return frequencyFactor;
    }

    public double getLevel()
    {
        return level;
    }

    public double getLevelScaling()
    {
        return levelScaling;
    }

    public boolean hasTremolo()
    {
        return tremolo;
    }

    public boolean hasVibrato()
    {
        return vibrato;
    }
}
