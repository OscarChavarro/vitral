package vsdk.toolkit.media.music.synthesis;

/**
Converts the registers of the chips of the OPL family (YM3812 and YMF262) to the
operators and the voices of FM synthesis, and back. The formats of instruments of
many games keep these bytes as they are, and an emulator of the chip takes them.
*/
public final class OplRegisters
{
    // The bits of the register 0x20
    private static final int TREMOLO = 0x80;
    private static final int VIBRATO = 0x40;
    private static final int HELD = 0x20;
    private static final int SCALED_BY_PITCH = 0x10;
    // The bit of the register 0xC0
    private static final int ADDITIVE = 0x01;

    /// The decibels of a step of the level and of the sustain level
    private static final double LEVEL_STEP = 0.75;
    private static final double SUSTAIN_STEP = 3.0;
    /// The last sustain level is much lower than the one before
    private static final double LAST_SUSTAIN = 93.0;
    // The decibels lost in each octave, and the times of the frequency, for each value of their bits
    private static final double[] SCALINGS = { 0.0, 3.0, 1.5, 6.0 };
    private static final double[] FACTORS = { 0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0,
                                              8.0, 9.0, 10.0, 10.0, 12.0, 12.0, 15.0, 15.0 };
    private static final FmWaveform[] WAVEFORMS = {
        FmWaveform.SINE, FmWaveform.HALF_SINE, FmWaveform.ABSOLUTE_SINE, FmWaveform.QUARTER_SINE,
        FmWaveform.DOUBLE_SINE, FmWaveform.DOUBLE_ABSOLUTE_SINE, FmWaveform.SQUARE, FmWaveform.LOGARITHMIC_SAWTOOTH
    };

    private OplRegisters()
    {
    }

    /**
    An operator from its five registers
    @param flags the one at 0x20: tremolo, vibrato, whether it is held, whether the pitch scales its rates, its factor
    @param levels the one at 0x40: the scaling of the level and the level
    @param attackAndDecay the one at 0x60
    @param sustainAndRelease the one at 0x80
    @param waveform the one at 0xE0: 3 bits, of which the YM3812 has only the low 2 ones
    */
    public static FmOperator operatorOf(int flags, int levels, int attackAndDecay, int sustainAndRelease, int waveform)
    {
        final int sustain = (sustainAndRelease >> 4) & 0x0F;
        final FmEnvelope envelope = new FmEnvelope((attackAndDecay >> 4) & 0x0F, attackAndDecay & 0x0F,
            sustain == 0x0F ? LAST_SUSTAIN : sustain * SUSTAIN_STEP, sustainAndRelease & 0x0F, (flags & HELD) != 0,
            (flags & SCALED_BY_PITCH) != 0);
        return new FmOperator(envelope, WAVEFORMS[waveform & 0x07], FACTORS[flags & 0x0F],
            (levels & 0x3F) * LEVEL_STEP, SCALINGS[(levels >> 6) & 0x03], (flags & TREMOLO) != 0,
            (flags & VIBRATO) != 0);
    }

    /**
    A voice from its operators and its register at 0xC0: the feedback and whether it is additive
    */
    public static FmVoice voiceOf(FmOperator modulator, FmOperator carrier, int connection, int keyOffset)
    {
        return new FmVoice(modulator, carrier, (connection >> 1) & 0x07, (connection & ADDITIVE) != 0, keyOffset);
    }

    /**
    The register at 0x20 of an operator
    */
    public static int flagsOf(FmOperator operator)
    {
        final FmEnvelope envelope = operator.getEnvelope();
        return (operator.hasTremolo() ? TREMOLO : 0) | (operator.hasVibrato() ? VIBRATO : 0) |
            (envelope.isHeld() ? HELD : 0) | (envelope.isScaledByPitch() ? SCALED_BY_PITCH : 0) |
            indexOf(FACTORS, operator.getFrequencyFactor());
    }

    /**
    The register at 0x40 of an operator
    */
    public static int levelsOf(FmOperator operator)
    {
        final int level = (int)Math.round(operator.getLevel() / LEVEL_STEP);
        return (indexOf(SCALINGS, operator.getLevelScaling()) << 6) | Math.min(0x3F, level);
    }

    /**
    The register at 0x60 of an operator
    */
    public static int attackAndDecayOf(FmOperator operator)
    {
        return (operator.getEnvelope().getAttackRate() << 4) | operator.getEnvelope().getDecayRate();
    }

    /**
    The register at 0x80 of an operator
    */
    public static int sustainAndReleaseOf(FmOperator operator)
    {
        final int sustain = (int)Math.round(operator.getEnvelope().getSustainLevel() / SUSTAIN_STEP);
        return (Math.min(0x0F, sustain) << 4) | operator.getEnvelope().getReleaseRate();
    }

    /**
    The register at 0xE0 of an operator
    */
    public static int waveformOf(FmOperator operator)
    {
        int index = 0;
        for ( int i = 0; i < WAVEFORMS.length; i++ ) {
            if ( WAVEFORMS[i] == operator.getWaveform() ) {
                index = i;
            }
        }
        return index;
    }

    /**
    The register at 0xC0 of a voice
    */
    public static int connectionOf(FmVoice voice)
    {
        return (voice.getFeedback() << 1) | (voice.isAdditive() ? ADDITIVE : 0);
    }

    /**
    The first place of a table with the value nearest to one
    */
    /// BORROW: `tableRef`: valid during the call.
    private static int indexOf(double[] tableRef, double value)
    {
        int nearest = 0;
        for ( int i = 1; i < tableRef.length; i++ ) {
            if ( Math.abs(tableRef[i] - value) < Math.abs(tableRef[nearest] - value) ) {
                nearest = i;
            }
        }
        return nearest;
    }
}
