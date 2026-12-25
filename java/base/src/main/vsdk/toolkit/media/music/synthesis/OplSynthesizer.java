package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiSynthesizer;

/**
A `MidiSynthesizer` that plays the instruments of an `FmInstrumentBank` in an `OplChip`, as the sound driver of a game
does with the chip of a sound card: each note takes one or two of its 18 channels, and the notes, the volumes and the
bends are registers. So it has the sound of the chip, with its steps and its noise, and the limits of it: a channel is
at the left, at the right or at both sides, and the notes that do not fit take the channels of other ones. The chip is
an OPL3, or an OPL2, with 9 channels, 4 waves and one side.

The chip gives its samples at its own rate, and they are interpolated to the one of the device. `FmSynthesizer` plays
the same instruments with the waves and the envelopes of the mathematics, with more voices and any pan.
*/
public class OplSynthesizer implements MidiSynthesizer
{
    /// The gain of the sum of the channels, which makes the music as loud as the one of `FmSynthesizer`
    private static final double GAIN = 1.35;
    /// The samples of the chip around a moment that its interpolation takes
    private static final int POINTS = 4;

    private final OplChip chip;
    private final boolean opl3;
    private final FmNotes notes;
    /// The last samples of the chip, the oldest one first
    private final double[] leftSide;
    private final double[] rightSide;
    /// The samples of the chip in each one of the device, and the part of one since the second of the last ones
    private double step;
    private double part;

    /**
    With an OPL3
    */
    public OplSynthesizer(FmInstrumentBank bank)
    {
        this(bank, true);
    }

    /**
    @param inOpl3 whether the chip is an OPL3 and not an OPL2
    */
    public OplSynthesizer(FmInstrumentBank bank, boolean inOpl3)
    {
        chip = new OplChip();
        opl3 = inOpl3;
        final OplSynthesizerVoice[] voices =
            new OplSynthesizerVoice[opl3 ? OplChip.CHANNELS : OplChip.CHANNELS_OF_HALF];
        for ( int i = 0; i < voices.length; i++ ) {
            voices[i] = new OplSynthesizerVoice(chip, i);
        }
        notes = new FmNotes(bank, voices);
        leftSide = new double[POINTS];
        rightSide = new double[POINTS];
        step = 1.0;
        part = 0.0;
        reset(OplChip.SAMPLE_RATE);
    }

    @Override
    public final void reset(int sampleRate)
    {
        notes.reset();
        chip.reset();
        chip.write(OplChip.NEW_MODE, opl3 ? 1 : 0);
        chip.write(OplChip.TEST, OplChip.CHOOSES_WAVEFORMS);
        chip.write(OplChip.KEYBOARD_SPLIT, OplChip.SPLITS_BY_SECOND_BIT);
        for ( int i = 0; i < POINTS; i++ ) {
            leftSide[i] = 0.0;
            rightSide[i] = 0.0;
        }
        step = (double)OplChip.SAMPLE_RATE / sampleRate;
        part = 0.0;
    }

    @Override
    public void processEvent(MidiEvent event)
    {
        notes.processEvent(event);
    }

    @Override
    public void setChannelAudible(int channel, boolean audible)
    {
        notes.setChannelAudible(channel, audible);
    }

    /// BORROW: `samplesRef`: valid during the call.
    @Override
    public void render(short[] samplesRef, int firstFrame, int frames)
    {
        for ( int i = firstFrame; i < firstFrame + frames; i++ ) {
            part += step;
            while ( part >= 1.0 ) {
                advanceChip();
                part -= 1.0;
            }
            samplesRef[2 * i] = toSample(interpolate(leftSide, part));
            samplesRef[2 * i + 1] = toSample(interpolate(rightSide, part));
        }
    }

    private void advanceChip()
    {
        for ( int i = 1; i < POINTS; i++ ) {
            leftSide[i - 1] = leftSide[i];
            rightSide[i - 1] = rightSide[i];
        }
        chip.advance();
        leftSide[POINTS - 1] = chip.getLeft();
        rightSide[POINTS - 1] = chip.getRight();
    }

    /**
    The curve of Catmull and Rom between the two points in the middle
    */
    /// BORROW: `pointsRef`: valid during the call.
    private static double interpolate(double[] pointsRef, double t)
    {
        final double slope = 0.5 * (pointsRef[2] - pointsRef[0]);
        final double nextSlope = 0.5 * (pointsRef[3] - pointsRef[1]);
        final double difference = pointsRef[1] - pointsRef[2];
        return (((2.0 * difference + slope + nextSlope) * t - 3.0 * difference - 2.0 * slope - nextSlope) * t + slope) *
            t + pointsRef[1];
    }

    private static short toSample(double value)
    {
        return (short)Math.max(Short.MIN_VALUE, Math.min(Short.MAX_VALUE, Math.round(GAIN * value)));
    }
}
