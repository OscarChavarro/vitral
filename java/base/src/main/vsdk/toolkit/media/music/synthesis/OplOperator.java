package vsdk.toolkit.media.music.synthesis;

/**
One of the operators of an `OplChip`: its registers, the phase of its wave and its envelope, which advance one sample at
a time with the numbers of the chip.

The envelope is an attenuation of 9 bits, in steps of 0.1875 dB. A rate has 6 bits: the 4 ones of the register and the 2
low ones that only the pitch gives. Each 4 rates go twice as fast.
*/
final class OplOperator
{
    /// The attenuation of the silence
    private static final int SILENCE = 511;
    /// From here an envelope that falls ends
    private static final int NEARLY_SILENCE = 504;
    private static final int LAST_RATE = 63;
    /// The rates (without their 2 low bits) that go with every sample, and the one whose attack takes no time
    private static final int FIRST_FAST_RATE = 12;
    private static final int INSTANT_RATE = 15;
    /// The bits of the phase under its step
    private static final int PHASE_FRACTION = 9;
    private static final int PHASE_MASK = (OplWaveTable.PERIOD << PHASE_FRACTION) - 1;
    /// Twice the times of the frequency for each value of their bits
    private static final int[] FACTORS = { 1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 20, 24, 24, 30, 30 };
    /// Which ones of 8 ticks move the envelope, for the 2 low bits of a slow rate
    private static final int[] TICKS_THAT_MOVE = { 0xAA, 0xBA, 0xEE, 0xFE };
    /// Which ones of 4 ticks move it twice, for the 2 low bits of a fast rate
    private static final int[] TICKS_THAT_DOUBLE = { 0x0, 0x1, 0x5, 0x7 };

    // The registers
    private boolean trembles;
    private boolean vibrates;
    private boolean held;
    private boolean scaledByPitch;
    private int factor;
    private int levelScaling;
    private int level;
    private int attackRate;
    private int decayRate;
    private int sustainLevel;
    private int releaseRate;
    private int waveform;
    // What the pitch of its channel gives
    private int frequency;
    private int block;
    private int rateOffset;
    private int pitchLoss;

    private FmEnvelopeStage stage;
    private int attenuation;
    private boolean pressed;
    /// The key was pressed again, and the next sample starts the note
    private boolean starting;
    private int phase;
    private int sample;
    private int sampleBefore;

    OplOperator()
    {
        reset();
    }

    void reset()
    {
        writeFlags(0);
        writeLevels(0);
        writeAttackAndDecay(0);
        writeSustainAndRelease(0);
        waveform = 0;
        setPitch(0, 0, 0, 0);
        stage = FmEnvelopeStage.OFF;
        attenuation = SILENCE;
        pressed = false;
        starting = false;
        phase = 0;
        sample = 0;
        sampleBefore = 0;
    }

    void writeFlags(int value)
    {
        trembles = (value & 0x80) != 0;
        vibrates = (value & 0x40) != 0;
        held = (value & 0x20) != 0;
        scaledByPitch = (value & 0x10) != 0;
        factor = FACTORS[value & 0x0F];
    }

    void writeLevels(int value)
    {
        levelScaling = (value >> 6) & 0x03;
        level = value & 0x3F;
    }

    void writeAttackAndDecay(int value)
    {
        attackRate = (value >> 4) & 0x0F;
        decayRate = value & 0x0F;
    }

    void writeSustainAndRelease(int value)
    {
        final int steps = (value >> 4) & 0x0F;
        sustainLevel = steps == 0x0F ? 0x1F : steps;
        releaseRate = value & 0x0F;
    }

    void writeWaveform(int value)
    {
        waveform = value;
    }

    /**
    @param inFrequency the 10 bits of the channel
    @param inBlock its octave
    @param inRateOffset what it adds to the rates scaled by the pitch, of 63
    @param inPitchLoss the attenuation of 6 dB for each octave
    */
    void setPitch(int inFrequency, int inBlock, int inRateOffset, int inPitchLoss)
    {
        frequency = inFrequency;
        block = inBlock;
        rateOffset = inRateOffset;
        pitchLoss = inPitchLoss;
    }

    /**
    The chip sees the keys when it makes a sample, so a program has to wait for one between a release and the next
    press; here it does not
    */
    void press()
    {
        starting = starting || !pressed;
        pressed = true;
    }

    void release()
    {
        pressed = false;
        starting = false;
    }

    boolean isOff()
    {
        return stage == FmEnvelopeStage.OFF && !starting;
    }

    int getSample()
    {
        return sample;
    }

    /**
    What the last two samples move the phase of the next one, in steps
    */
    int getFeedback(int strength)
    {
        return strength == 0 ? 0 : (sample + sampleBefore) >> (9 - strength);
    }

    /**
    Makes the next sample
    @param modulation what is added to the phase, in steps
    @param clock the samples of the chip before this one
    @param tremolo the attenuation of the tremolo now
    @param vibratoStep the moment of the vibrato, from 0 to 7
    @param deepVibrato 14 cents instead of 7
    */
    void advance(int modulation, int clock, int tremolo, int vibratoStep, boolean deepVibrato)
    {
        sampleBefore = sample;
        final int loss = Math.min(SILENCE, attenuation + (level << 2) + scalingLoss() + (trembles ? tremolo : 0));
        sample = OplWaveTable.sampleOf(waveform, (phase >> PHASE_FRACTION) + modulation, loss);
        if ( starting ) {
            phase = 0;
        }
        advanceEnvelope(clock);
        phase = (phase + phaseStep(vibratoStep, deepVibrato)) & PHASE_MASK;
    }

    private int scalingLoss()
    {
        switch ( levelScaling ) {
          case 1:
            return pitchLoss >> 1;
          case 2:
            return pitchLoss >> 2;
          case 3:
            return pitchLoss;
          default:
            return 0;
        }
    }

    private int phaseStep(int vibratoStep, boolean deepVibrato)
    {
        int moved = frequency;
        if ( vibrates ) {
            // A wave of 8 steps: 0, 1/2, 1, 1/2, 0, -1/2, -1, -1/2 of the 3 high bits of the frequency
            int range = (vibratoStep & 3) == 0 ? 0 : (frequency >> 7) >> (vibratoStep & 1);
            range = deepVibrato ? range : range >> 1;
            moved += vibratoStep < 4 ? range : -range;
        }
        return ((moved << block) >> 1) * factor >> 1;
    }

    //= The envelope ===========================================================

    private void advanceEnvelope(int clock)
    {
        if ( starting ) {
            // It starts from where the note before left it
            attenuation = rateOf(attackRate) >> 2 == INSTANT_RATE ? 0 : attenuation;
            stage = FmEnvelopeStage.ATTACK;
            starting = false;
            return;
        }
        switch ( stage ) {
          case ATTACK:
            if ( attenuation == 0 ) {
                stage = FmEnvelopeStage.DECAY;
            }
            else if ( pressed && rateOf(attackRate) >> 2 != INSTANT_RATE ) {
                // It approaches the maximum by a part of what is left
                attenuation += ~attenuation * stepOf(attackRate, clock) >> 3;
            }
            break;
          case DECAY:
            if ( attenuation >> 4 == sustainLevel ) {
                stage = FmEnvelopeStage.SUSTAIN;
            }
            else {
                fall(decayRate, clock);
            }
            break;
          case SUSTAIN:
            if ( !held ) {
                fall(releaseRate, clock);
            }
            break;
          case RELEASE:
            fall(releaseRate, clock);
            break;
          default:
            break;
        }
        if ( !pressed && stage != FmEnvelopeStage.OFF ) {
            stage = FmEnvelopeStage.RELEASE;
        }
    }

    private void fall(int rate, int clock)
    {
        if ( attenuation < NEARLY_SILENCE ) {
            attenuation += stepOf(rate, clock);
            return;
        }
        attenuation = SILENCE;
        if ( stage == FmEnvelopeStage.RELEASE ) {
            stage = FmEnvelopeStage.OFF;
        }
    }

    private int rateOf(int rate)
    {
        return Math.min(LAST_RATE, 4 * rate + (scaledByPitch ? rateOffset : rateOffset >> 2));
    }

    /**
    What a rate moves the envelope in this sample: the slow ones move it one step in some ticks of the clock of the
    envelopes, which goes once each two samples, and the fast ones up to 4 steps in every sample
    */
    private int stepOf(int rate, int clock)
    {
        if ( rate == 0 ) {
            return 0;
        }
        final int whole = rateOf(rate);
        final int speed = whole >> 2;
        final int part = whole & 3;
        // The chip uses in each tick what it computed in the one before
        final int tick = (clock >> 1) - 1;
        final boolean ticks = (clock & 1) != 0;
        if ( speed < FIRST_FAST_RATE ) {
            final int wait = FIRST_FAST_RATE - 1 - speed;
            return ticks && (tick & ((1 << wait) - 1)) == 0 ? (TICKS_THAT_MOVE[part] >> ((tick >> wait) & 7)) & 1 : 0;
        }
        final int twice = (TICKS_THAT_DOUBLE[part] >> (tick & 3)) & 1;
        if ( speed == FIRST_FAST_RATE ) {
            return twice == 1 || ticks ? 1 : 0;
        }
        return Math.min(4, 1 << (speed - FIRST_FAST_RATE - 1 + twice));
    }
}
