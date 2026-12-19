package vsdk.toolkit.media.music.synthesis;

/**
The waves of an `FmVoice` in some periods of its note, to see what its modulator and its feedback do to its carrier:
the one of the modulator, with its feedback, the one that the carrier would have alone, and the one that is heard
*/
public final class FmVoiceWave
{
    /// The turns before the ones of the wave, in which the feedback settles
    private static final int TURNS_BEFORE = 4;

    private final double[] modulator;
    private final double[] carrier;
    private final double[] sound;

    /**
    @param modulatorLoss the decibels of the modulator under its maximum, as FmSynthesizerOperator.getLoss gives them
    @param carrierLoss the ones of the carrier
    @param turns the periods of the note
    */
    public FmVoiceWave(FmVoice voice, double modulatorLoss, double carrierLoss, int turns, int samplesPerTurn)
    {
        modulator = new double[turns * samplesPerTurn];
        carrier = new double[turns * samplesPerTurn];
        sound = new double[turns * samplesPerTurn];
        final FmOperator first = voice.getModulator();
        final FmOperator second = voice.getCarrier();
        final double modulatorGain = FmSynthesizerOperator.gainOf(modulatorLoss);
        final double carrierGain = FmSynthesizerOperator.gainOf(carrierLoss);
        final double feedback = FmSynthesizerVoice.feedbackOf(voice);
        final int before = TURNS_BEFORE * samplesPerTurn;
        double last = 0.0;
        double lastButOne = 0.0;
        for ( int i = 0; i < before + sound.length; i++ ) {
            final double turn = (double)i / samplesPerTurn;
            final double moved = modulatorGain * FmSynthesizerOperator.waveOf(first.getWaveform(),
                turn * first.getFrequencyFactor() + (last + lastButOne) * feedback);
            lastButOne = last;
            last = moved;
            if ( i >= before ) {
                final double phase = turn * second.getFrequencyFactor();
                final double alone = carrierGain * FmSynthesizerOperator.waveOf(second.getWaveform(), phase);
                modulator[i - before] = moved;
                carrier[i - before] = alone;
                sound[i - before] = voice.isAdditive() ? moved + alone :
                    carrierGain * FmSynthesizerOperator.waveOf(second.getWaveform(),
                        phase + moved * FmSynthesizerVoice.MODULATION_DEPTH);
            }
        }
    }

    /**
    The waves with both operators at the top of their envelopes
    */
    public static FmVoiceWave atTheTop(FmVoice voice, int turns, int samplesPerTurn)
    {
        return new FmVoiceWave(voice, voice.getModulator().getLevel(), voice.getCarrier().getLevel(), turns,
            samplesPerTurn);
    }

    public int getSampleCount()
    {
        return sound.length;
    }

    public double getModulator(int index)
    {
        return modulator[index];
    }

    public double getCarrier(int index)
    {
        return carrier[index];
    }

    /**
    What is heard, from -1 to 1, or from -2 to 2 when both operators are heard
    */
    public double getSound(int index)
    {
        return sound[index];
    }
}
