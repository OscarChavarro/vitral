package vsdk.toolkit.media.music.synthesis;

/**
An operator of a note that plays, with the data of an `FmOperator`: a wave whose
phase another one may move, under an envelope in decibels, with the times of the
chips of the OPL family.

The envelope changes once in each block of samples, and goes smoothly from one
block to the next.
*/
public class FmSynthesizerOperator
{
    /// The attenuation that is not heard, in decibels
    public static final double SILENCE = 96.0;

    /// The seconds from silence to the maximum, and back, with the lowest rate that moves (4 of 63)
    private static final double ATTACK_SECONDS = 2.826;
    private static final double DECAY_SECONDS = 39.281;
    /// The rate, of 63, from which the attack takes no time
    private static final int INSTANT_RATE = 60;
    /// The attack approaches the maximum by this many times e
    private static final double ATTACK_SHAPE = 6.24;
    /// The attack ends when it is this near to the maximum, in decibels
    private static final double ATTACK_END = 0.1875;
    /// The depth of the tremolo, in decibels
    private static final double TREMOLO_DEPTH = 1.0;
    /// The vibrato moves the pitch this part of it
    private static final double VIBRATO_DEPTH = 0.004;
    /// The frequency from which the level falls with the pitch
    private static final double SCALING_FREQUENCY = 48.55;
    /// The times that the logarithmic sawtooth would halve in a whole turn
    private static final double SAWTOOTH_OCTAVES = 32.0;

    private double sampleRate;
    private FmEnvelopeStage stage;
    private double attenuation;
    /// The decibels under the maximum in the block, with the ones of the level and of the pitch
    private double loss;
    /// The decibels of the level of the operator and of the pitch
    private double level;
    private double scaling;
    private double sustainLevel;
    private boolean stays;
    private boolean trembles;
    private boolean vibrates;
    private double multiplier;
    private FmWaveform waveform;
    private int attackRate;
    private int decayRate;
    private int releaseRate;
    private boolean scalesRates;
    private double scale;
    /// The rate added by the pitch, of 63
    private int rateOffset;
    /// The phase, in turns, and what it grows in each sample
    private double phase;
    private double phaseStep;
    /// The gain, and what it grows in each sample of the block
    private double gain;
    private double gainStep;

    public FmSynthesizerOperator()
    {
        sampleRate = 1.0;
        stage = FmEnvelopeStage.OFF;
        attenuation = SILENCE;
        loss = SILENCE;
        level = 0.0;
        scaling = 0.0;
        sustainLevel = 0.0;
        stays = false;
        trembles = false;
        vibrates = false;
        multiplier = 1.0;
        waveform = FmWaveform.SINE;
        attackRate = 0;
        decayRate = 0;
        releaseRate = 0;
        scalesRates = false;
        scale = 0.0;
        rateOffset = 0;
        phase = 0.0;
        phaseStep = 0.0;
        gain = 0.0;
        gainStep = 0.0;
    }

    /**
    Starts a note
    */
    public void start(FmOperator operator, double inSampleRate, double frequency)
    {
        final FmEnvelope envelope = operator.getEnvelope();
        sampleRate = inSampleRate;
        trembles = operator.hasTremolo();
        vibrates = operator.hasVibrato();
        stays = envelope.isHeld();
        scalesRates = envelope.isScaledByPitch();
        multiplier = operator.getFrequencyFactor();
        attackRate = envelope.getAttackRate();
        decayRate = envelope.getDecayRate();
        sustainLevel = envelope.getSustainLevel();
        releaseRate = envelope.getReleaseRate();
        waveform = operator.getWaveform();
        scale = operator.getLevelScaling();
        setLevel(operator.getLevel());
        setFrequency(frequency);
        phase = 0.0;
        gain = 0.0;
        attenuation = SILENCE;
        loss = SILENCE;
        stage = FmEnvelopeStage.ATTACK;
    }

    /**
    The decibels under the maximum, without the ones of the envelope
    */
    public void setLevel(double decibels)
    {
        level = decibels;
    }

    public double getLevel()
    {
        return level;
    }

    /**
    The frequency of the voice, before the multiplier
    */
    public void setFrequency(double frequency)
    {
        phaseStep = frequency * multiplier / sampleRate;
        final double octaves = Math.max(0.0, Math.log(frequency / SCALING_FREQUENCY) / Math.log(2.0));
        scaling = scale * octaves;
        // The chip adds two rates of 63 for each octave, or one for each two octaves
        final int octave = (int)Math.floor(Math.min(7.0, octaves));
        rateOffset = scalesRates ? 2 * octave + 1 : octave >> 1;
    }

    /**
    The key is released
    */
    public void release()
    {
        if ( stage != FmEnvelopeStage.OFF ) {
            stage = FmEnvelopeStage.RELEASE;
        }
    }

    public boolean isOff()
    {
        return stage == FmEnvelopeStage.OFF;
    }

    /**
    The envelope and the gain of the next block of samples
    @param tremolo from 0 to 1, the moment of the tremolo of all the voices
    */
    public void startBlock(int samples, double tremolo)
    {
        advanceEnvelope(samples / sampleRate);
        final double decibels = attenuation + level + scaling + (trembles ? tremolo * TREMOLO_DEPTH : 0.0);
        final boolean silent = stage == FmEnvelopeStage.OFF || decibels >= SILENCE;
        loss = silent ? SILENCE : decibels;
        gainStep = (gainOf(loss) - gain) / samples;
    }

    /**
    The decibels under the maximum of the last block that was started, up to SILENCE
    */
    public double getLoss()
    {
        return loss;
    }

    /**
    The part of the maximum that some decibels under it leave
    */
    public static double gainOf(double decibels)
    {
        return decibels >= SILENCE ? 0.0 : Math.pow(10.0, -decibels / 20.0);
    }

    private void advanceEnvelope(double seconds)
    {
        switch ( stage ) {
          case ATTACK:
            advanceAttack(seconds);
            break;
          case DECAY:
            attenuation += SILENCE * speedOf(decayRate, DECAY_SECONDS) * seconds;
            if ( attenuation >= sustainLevel ) {
                attenuation = sustainLevel;
                stage = FmEnvelopeStage.SUSTAIN;
            }
            break;
          case SUSTAIN:
            if ( stays ) {
                break;
            }
            fade(seconds);
            break;
          case RELEASE:
            fade(seconds);
            break;
          default:
            break;
        }
    }

    private void advanceAttack(double seconds)
    {
        if ( effectiveRate(attackRate) >= INSTANT_RATE ) {
            attenuation = 0.0;
        }
        else {
            attenuation *= Math.exp(-ATTACK_SHAPE * speedOf(attackRate, ATTACK_SECONDS) * seconds);
        }
        if ( attenuation < ATTACK_END ) {
            attenuation = 0.0;
            stage = FmEnvelopeStage.DECAY;
        }
    }

    private void fade(double seconds)
    {
        attenuation += SILENCE * speedOf(releaseRate, DECAY_SECONDS) * seconds;
        if ( attenuation >= SILENCE ) {
            attenuation = SILENCE;
            stage = FmEnvelopeStage.OFF;
        }
    }

    private int effectiveRate(int rate)
    {
        return Math.min(63, 4 * rate + rateOffset);
    }

    /**
    The part of the whole way that a rate goes in a second: twice for each four
    rates; nothing for the rate 0
    */
    private double speedOf(int rate, double secondsOfTheLowest)
    {
        return rate == 0 ? 0.0 : Math.pow(2.0, (effectiveRate(rate) - 4) / 4.0) / secondsOfTheLowest;
    }

    /**
    The next sample, from -1 to 1
    @param modulation what another wave adds to the phase, in turns
    @param vibrato from -1 to 1, the moment of the vibrato of all the voices
    */
    public double nextSample(double modulation, double vibrato)
    {
        final double turns = phase + modulation;
        final double sample = waveOf(waveform, turns) * gain;
        phase += vibrates ? phaseStep * (1.0 + vibrato * VIBRATO_DEPTH) : phaseStep;
        if ( phase >= 1.0 ) {
            phase -= Math.floor(phase);
        }
        gain += gainStep;
        return sample;
    }

    /**
    A wave at a moment, from -1 to 1
    @param turns the periods from its start
    */
    public static double waveOf(FmWaveform waveform, double turns)
    {
        final double turn = turns - Math.floor(turns);
        final double sine = Math.sin(2.0 * Math.PI * turn);
        switch ( waveform ) {
          case HALF_SINE:
            return Math.max(0.0, sine);
          case ABSOLUTE_SINE:
            return Math.abs(sine);
          case QUARTER_SINE:
            return turn < 0.25 || turn >= 0.5 && turn < 0.75 ? Math.abs(sine) : 0.0;
          case DOUBLE_SINE:
            return turn < 0.5 ? Math.sin(4.0 * Math.PI * turn) : 0.0;
          case DOUBLE_ABSOLUTE_SINE:
            return turn < 0.5 ? Math.abs(Math.sin(4.0 * Math.PI * turn)) : 0.0;
          case SQUARE:
            return turn < 0.5 ? 1.0 : -1.0;
          case LOGARITHMIC_SAWTOOTH:
            return turn < 0.5 ? Math.pow(2.0, -SAWTOOTH_OCTAVES * turn)
                : -Math.pow(2.0, -SAWTOOTH_OCTAVES * (1.0 - turn));
          default:
            return sine;
        }
    }
}
