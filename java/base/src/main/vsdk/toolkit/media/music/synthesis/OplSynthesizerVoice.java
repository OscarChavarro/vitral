package vsdk.toolkit.media.music.synthesis;

/**
A note of `OplSynthesizer`: one of the channels of its chip, which it plays by writing its registers
*/
final class OplSynthesizerVoice extends FmPlayedVoice
{
    /// The decibels of each step of the level of an operator, and its last step
    private static final double LEVEL_STEP = 0.75;
    private static final int LAST_LEVEL = 0x3F;
    private static final int SCALING = 0xC0;
    private static final int FASTEST_RELEASE = 0x0F;
    private static final int LAST_FREQUENCY = 1023;
    private static final int LAST_BLOCK = 7;
    /// The bits of the phase of the chip, with the ones that a block moves
    private static final int PHASE = 1 << 20;
    /// A channel of the chip is at one side or at both: the pans from which the driver of Doom leaves one
    private static final int LAST_LEFT_PAN = 48;
    private static final int FIRST_RIGHT_PAN = 96;

    private final OplChip chip;
    private final int place;
    private FmVoice data;
    private double pitch;
    /// The register of the key without the key, and the one of the connection without the sides
    private int blockAndFrequency;
    private int connection;
    private int sides;
    /// The steps of the level that the note loses
    private int loss;
    private boolean heard;

    /**
    @param inPlace the channel of the chip
    */
    OplSynthesizerVoice(OplChip inChip, int inPlace)
    {
        chip = inChip;
        place = inPlace;
        data = null;
        pitch = 0.0;
        blockAndFrequency = 0;
        connection = 0;
        sides = 0;
        loss = 0;
        heard = true;
    }

    @Override
    protected void start(FmVoice inData, double inPitch, double bend)
    {
        data = inData;
        pitch = inPitch;
        // The chip starts a note only when its key goes down
        writeToChannel(OplChip.KEY_AND_BLOCK, blockAndFrequency);
        writeOperator(data.getModulator(), false);
        writeOperator(data.getCarrier(), true);
        connection = OplRegisters.connectionOf(data);
        writePitch(bend, OplChip.PRESSED);
    }

    private void writeOperator(FmOperator operator, boolean carrier)
    {
        writeToOperator(OplChip.FLAGS, carrier, OplRegisters.flagsOf(operator));
        writeToOperator(OplChip.LEVELS, carrier, OplRegisters.levelsOf(operator));
        writeToOperator(OplChip.ATTACK_AND_DECAY, carrier, OplRegisters.attackAndDecayOf(operator));
        writeToOperator(OplChip.SUSTAIN_AND_RELEASE, carrier, OplRegisters.sustainAndReleaseOf(operator));
        writeToOperator(OplChip.WAVEFORM, carrier, OplRegisters.waveformOf(operator));
    }

    @Override
    protected void releaseOperators()
    {
        writeToChannel(OplChip.KEY_AND_BLOCK, blockAndFrequency);
    }

    /**
    It ends in some milliseconds, without a click
    */
    @Override
    protected void silence()
    {
        writeToOperator(OplChip.SUSTAIN_AND_RELEASE, false, FASTEST_RELEASE);
        writeToOperator(OplChip.SUSTAIN_AND_RELEASE, true, FASTEST_RELEASE);
        releaseOperators();
    }

    @Override
    public boolean isActive()
    {
        return !chip.isSilent(place);
    }

    @Override
    protected void setBend(double bend)
    {
        writePitch(bend, isReleased() ? 0 : OplChip.PRESSED);
    }

    /**
    The frequency of 10 bits in the lowest octave where it fits, which is the one with more precision
    */
    private void writePitch(double bend, int key)
    {
        final double steps = FmSynthesizer.frequencyOf(pitch + bend) * PHASE / OplChip.SAMPLE_RATE;
        int block = 0;
        while ( block < LAST_BLOCK && Math.round(steps / (1 << block)) > LAST_FREQUENCY ) {
            block++;
        }
        final int frequency = (int)Math.min(LAST_FREQUENCY, Math.round(steps / (1 << block)));
        blockAndFrequency = (block << 2) | (frequency >> 8);
        writeToChannel(OplChip.FREQUENCY, frequency & 0xFF);
        writeToChannel(OplChip.KEY_AND_BLOCK, blockAndFrequency | key);
    }

    @Override
    protected void setLoss(double decibels)
    {
        loss = (int)Math.min(LAST_LEVEL, Math.round(decibels / LEVEL_STEP));
        writeLevels();
        // The last level of the chip is not the silence
        heard = decibels < FmSynthesizerOperator.SILENCE;
        writeSides();
    }

    /**
    The OPL2 has one side, which is always heard: there a note without sides has the last level
    */
    private void writeLevels()
    {
        final int steps = sides != 0 || chip.isOpl3() ? loss : LAST_LEVEL;
        final int carrierLevels = OplRegisters.levelsOf(data.getCarrier());
        writeToOperator(OplChip.LEVELS, true,
            (carrierLevels & SCALING) | Math.min(LAST_LEVEL, (carrierLevels & LAST_LEVEL) + steps));
        if ( data.isAdditive() ) {
            final int modulatorLevels = OplRegisters.levelsOf(data.getModulator());
            writeToOperator(OplChip.LEVELS, false,
                (modulatorLevels & SCALING) | Math.max(modulatorLevels & LAST_LEVEL, steps));
        }
    }

    @Override
    protected void setPlace(int pan, boolean audible)
    {
        sides = 0;
        if ( audible ) {
            sides |= pan < FIRST_RIGHT_PAN ? OplChip.LEFT : 0;
            sides |= pan > LAST_LEFT_PAN ? OplChip.RIGHT : 0;
        }
        if ( !chip.isOpl3() ) {
            writeLevels();
        }
        writeSides();
    }

    private void writeSides()
    {
        writeToChannel(OplChip.CONNECTION, connection | (heard ? sides : 0));
    }

    private void writeToChannel(int first, int value)
    {
        chip.write(OplChip.channelRegisterOf(first, place), value);
    }

    private void writeToOperator(int first, boolean carrier, int value)
    {
        chip.write(OplChip.operatorRegisterOf(first, place, carrier), value);
    }
}
