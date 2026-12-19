package vsdk.toolkit.media.music.synthesis;

/**
A chip of the OPL family made by software, the one of the Adlib and Sound Blaster cards: the program writes its
registers, and it gives its samples at its own rate. It is a YMF262 (OPL3), with 18 channels, 8 waves and two sides, or,
while the bit NEW of the register 0x105 is 0, a YM3812 (OPL2), with the first 9 channels, 4 waves and one side.

It computes with the integers of the chip: the logarithms of the waves, the phases, the steps of the envelopes, and the
clocks of the tremolo and the vibrato. It leaves out what the music of the games that use instruments of two operators
does not need: the channels of four operators of the OPL3, the five sounds of percussion of the register 0xBD, the
timers, and the speech mode.

The registers of the second half of the channels are the ones of the first half plus 0x100.
*/
public class OplChip
{
    /// The samples of a second: the clock of 14.31818 MHz of the cards divided by 288
    public static final int SAMPLE_RATE = 49716;
    public static final int CHANNELS = 18;
    /// The channels of each half of the registers
    public static final int CHANNELS_OF_HALF = 9;
    public static final int SECOND_HALF = 0x100;
    /// The first register of the operators: flags, levels, rates and waves
    public static final int FLAGS = 0x20;
    public static final int LEVELS = 0x40;
    public static final int ATTACK_AND_DECAY = 0x60;
    public static final int SUSTAIN_AND_RELEASE = 0x80;
    public static final int WAVEFORM = 0xE0;
    /// The first register of the channels: the low bits of the frequency, then the key, the octave and the high bits,
    /// and the feedback, the connection and the sides
    public static final int FREQUENCY = 0xA0;
    public static final int KEY_AND_BLOCK = 0xB0;
    public static final int CONNECTION = 0xC0;
    /// The registers of the whole chip
    public static final int TEST = 0x01;
    public static final int KEYBOARD_SPLIT = 0x08;
    public static final int DEPTHS = 0xBD;
    public static final int NEW_MODE = 0x105;
    // Their bits
    public static final int CHOOSES_WAVEFORMS = 0x20;
    public static final int SPLITS_BY_SECOND_BIT = 0x40;
    public static final int DEEP_TREMOLO = 0x80;
    public static final int DEEP_VIBRATO = 0x40;
    public static final int PRESSED = 0x20;
    public static final int LEFT = 0x10;
    public static final int RIGHT = 0x20;

    /// The samples of each step of the tremolo and of the vibrato, and the steps of the tremolo
    private static final int TREMOLO_STEP = 64;
    private static final int TREMOLO_STEPS = 210;
    private static final int VIBRATO_STEP = 1024;
    /// The samples after which the clocks of the tremolo, of the vibrato and of the slowest rate start again together
    private static final int CLOCK_PERIOD = 1720320;
    /// The operators in each group of registers: three modulators and their carriers
    private static final int OPERATORS_OF_GROUP = 6;
    private static final int REGISTERS_OF_GROUP = 8;
    /// The attenuation of 6 dB for each octave at the highest block, for the 4 high bits of the frequency
    private static final int[] PITCH_LOSSES = { 0, 32, 40, 45, 48, 51, 53, 55, 56, 58, 59, 60, 61, 62, 63, 64 };

    private final OplOperator[] modulators;
    private final OplOperator[] carriers;
    private final int[] frequencies;
    private final int[] blocks;
    private final int[] feedbacks;
    private final boolean[] added;
    private final boolean[] atLeft;
    private final boolean[] atRight;
    /// The waves as they were written, because the mode changes which ones there are
    private final int[] waveforms;
    private boolean opl3;
    private boolean choosesWaveforms;
    private boolean splitsBySecondBit;
    private boolean deepTremolo;
    private boolean deepVibrato;
    private int clock;
    private int left;
    private int right;

    public OplChip()
    {
        modulators = new OplOperator[CHANNELS];
        carriers = new OplOperator[CHANNELS];
        for ( int i = 0; i < CHANNELS; i++ ) {
            modulators[i] = new OplOperator();
            carriers[i] = new OplOperator();
        }
        frequencies = new int[CHANNELS];
        blocks = new int[CHANNELS];
        feedbacks = new int[CHANNELS];
        added = new boolean[CHANNELS];
        atLeft = new boolean[CHANNELS];
        atRight = new boolean[CHANNELS];
        waveforms = new int[2 * CHANNELS];
        reset();
    }

    /**
    Silence, with every register at 0
    */
    public final void reset()
    {
        for ( int i = 0; i < CHANNELS; i++ ) {
            modulators[i].reset();
            carriers[i].reset();
            frequencies[i] = 0;
            blocks[i] = 0;
            feedbacks[i] = 0;
            added[i] = false;
            atLeft[i] = false;
            atRight[i] = false;
            waveforms[2 * i] = 0;
            waveforms[2 * i + 1] = 0;
        }
        opl3 = false;
        choosesWaveforms = false;
        splitsBySecondBit = false;
        deepTremolo = false;
        deepVibrato = false;
        clock = 0;
        left = 0;
        right = 0;
    }

    /**
    The register of an operator of a channel
    @param first FLAGS, LEVELS, ATTACK_AND_DECAY, SUSTAIN_AND_RELEASE or WAVEFORM
    */
    public static int operatorRegisterOf(int first, int channel, boolean carrier)
    {
        final int place = channel % CHANNELS_OF_HALF;
        return channelRegisterOf(first, channel) - place + place / 3 * REGISTERS_OF_GROUP + place % 3 +
            (carrier ? OPERATORS_OF_GROUP / 2 : 0);
    }

    /**
    The register of a channel
    @param first FREQUENCY, KEY_AND_BLOCK or CONNECTION
    */
    public static int channelRegisterOf(int first, int channel)
    {
        return (channel < CHANNELS_OF_HALF ? 0 : SECOND_HALF) + first + channel % CHANNELS_OF_HALF;
    }

    /**
    Writes one of its registers; the ones of what it leaves out do nothing
    @param register from 0 to 0x1FF
    */
    public void write(int register, int value)
    {
        final int half = register & SECOND_HALF;
        final int low = register & 0xFF;
        if ( register == NEW_MODE ) {
            opl3 = (value & 1) != 0;
            chooseWaveforms();
        }
        else if ( low == DEPTHS && half == 0 ) {
            deepTremolo = (value & DEEP_TREMOLO) != 0;
            deepVibrato = (value & DEEP_VIBRATO) != 0;
        }
        else if ( low >= FREQUENCY && low < WAVEFORM ) {
            final int place = low & 0x0F;
            if ( place < CHANNELS_OF_HALF ) {
                writeChannel(low & 0xF0, place + (half == 0 ? 0 : CHANNELS_OF_HALF), value);
            }
        }
        else if ( low >= FLAGS ) {
            writeOperator(low & 0xE0, low & 0x1F, half == 0 ? 0 : CHANNELS_OF_HALF, value);
        }
        else if ( register == TEST ) {
            choosesWaveforms = (value & CHOOSES_WAVEFORMS) != 0;
            chooseWaveforms();
        }
        else if ( register == KEYBOARD_SPLIT ) {
            splitsBySecondBit = (value & SPLITS_BY_SECOND_BIT) != 0;
            for ( int i = 0; i < CHANNELS; i++ ) {
                changePitch(i);
            }
        }
    }

    private void writeChannel(int first, int channel, int value)
    {
        switch ( first ) {
          case FREQUENCY:
            frequencies[channel] = (frequencies[channel] & 0x300) | (value & 0xFF);
            changePitch(channel);
            break;
          case KEY_AND_BLOCK:
            frequencies[channel] = (frequencies[channel] & 0xFF) | ((value & 3) << 8);
            blocks[channel] = (value >> 2) & 7;
            changePitch(channel);
            if ( (value & PRESSED) != 0 ) {
                modulators[channel].press();
                carriers[channel].press();
            }
            else {
                modulators[channel].release();
                carriers[channel].release();
            }
            break;
          case CONNECTION:
            added[channel] = (value & 1) != 0;
            feedbacks[channel] = (value >> 1) & 7;
            atLeft[channel] = (value & LEFT) != 0;
            atRight[channel] = (value & RIGHT) != 0;
            break;
          default:
            break;
        }
    }

    private void writeOperator(int first, int place, int firstChannel, int value)
    {
        final int group = place / REGISTERS_OF_GROUP;
        final int inGroup = place % REGISTERS_OF_GROUP;
        if ( group > 2 || inGroup >= OPERATORS_OF_GROUP ) {
            return;
        }
        final int channel = firstChannel + 3 * group + inGroup % 3;
        final boolean carrier = inGroup >= 3;
        final OplOperator operator = carrier ? carriers[channel] : modulators[channel];
        switch ( first ) {
          case FLAGS:
            operator.writeFlags(value);
            break;
          case LEVELS:
            operator.writeLevels(value);
            break;
          case ATTACK_AND_DECAY:
            operator.writeAttackAndDecay(value);
            break;
          case SUSTAIN_AND_RELEASE:
            operator.writeSustainAndRelease(value);
            break;
          default:
            waveforms[2 * channel + (carrier ? 1 : 0)] = value & 7;
            chooseWaveforms();
            break;
        }
    }

    /**
    The OPL2 has the first 4 waves, when its register TEST lets the program choose them
    */
    private void chooseWaveforms()
    {
        int mask = 7;
        if ( !opl3 ) {
            mask = choosesWaveforms ? 3 : 0;
        }
        for ( int i = 0; i < CHANNELS; i++ ) {
            modulators[i].writeWaveform(waveforms[2 * i] & mask);
            carriers[i].writeWaveform(waveforms[2 * i + 1] & mask);
        }
    }

    private void changePitch(int channel)
    {
        final int frequency = frequencies[channel];
        final int block = blocks[channel];
        final int rateOffset = 2 * block + ((frequency >> (splitsBySecondBit ? 8 : 9)) & 1);
        final int loss = Math.max(0, 4 * PITCH_LOSSES[frequency >> 6] - 32 * (8 - block));
        modulators[channel].setPitch(frequency, block, rateOffset, loss);
        carriers[channel].setPitch(frequency, block, rateOffset, loss);
    }

    /**
    Makes the next sample of both sides, the ones of `getLeft` and `getRight`
    */
    public void advance()
    {
        final int tremoloStep = clock / TREMOLO_STEP % TREMOLO_STEPS;
        final int tremolo = Math.min(tremoloStep, TREMOLO_STEPS - tremoloStep) >> (deepTremolo ? 2 : 4);
        final int vibratoStep = clock / VIBRATO_STEP & 7;
        final int channels = opl3 ? CHANNELS : CHANNELS_OF_HALF;
        left = 0;
        right = 0;
        for ( int i = 0; i < channels; i++ ) {
            final OplOperator modulator = modulators[i];
            final OplOperator carrier = carriers[i];
            modulator.advance(modulator.getFeedback(feedbacks[i]), clock, tremolo, vibratoStep, deepVibrato);
            carrier.advance(added[i] ? 0 : modulator.getSample(), clock, tremolo, vibratoStep, deepVibrato);
            final int sample = carrier.getSample() + (added[i] ? modulator.getSample() : 0);
            left += atLeft[i] || !opl3 ? sample : 0;
            right += atRight[i] || !opl3 ? sample : 0;
        }
        clock = (clock + 1) % CLOCK_PERIOD;
    }

    /**
    Whether it is a YMF262, as the bit NEW says, and not a YM3812
    */
    public boolean isOpl3()
    {
        return opl3;
    }

    /**
    Whether both operators of a channel ended their notes: as in the chip, its
    samples are then 0 and -1
    */
    public boolean isSilent(int channel)
    {
        return modulators[channel].isOff() && carriers[channel].isOff();
    }

    /**
    The sample at the left, the sum of its channels: a channel alone goes from -8170 to 8168, and all of them may be out
    of 16 bits
    */
    public int getLeft()
    {
        return left;
    }

    public int getRight()
    {
        return right;
    }
}
