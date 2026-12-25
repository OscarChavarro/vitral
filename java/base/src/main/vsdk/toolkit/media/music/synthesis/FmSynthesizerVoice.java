package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
A note of `FmSynthesizer`, played with one of the voices of its instrument
*/
public class FmSynthesizerVoice extends FmPlayedVoice
{
    /// The turns that a modulator at its maximum moves the phase of its carrier
    public static final double MODULATION_DEPTH = 4.0;

    private final FmSynthesizerOperator modulator;
    private final FmSynthesizerOperator carrier;
    private boolean active;
    private double sampleRate;
    private int pan;
    private boolean audible;
    /// The semitones from the key to what sounds, without the bend
    private double pitch;
    private double feedback;
    /// Whether both operators are heard
    private boolean added;
    private double modulatorLevel;
    private double carrierLevel;
    private double last;
    private double lastButOne;

    public FmSynthesizerVoice()
    {
        modulator = new FmSynthesizerOperator();
        carrier = new FmSynthesizerOperator();
        active = false;
        sampleRate = 1.0;
        pan = GeneralMidi.CENTERED_PAN;
        audible = true;
        pitch = 0.0;
        feedback = 0.0;
        added = false;
        modulatorLevel = 0.0;
        carrierLevel = 0.0;
        last = 0.0;
        lastButOne = 0.0;
    }

    /**
    The part of the sum of the last two samples of the modulator that moves its own phase, in turns: all of it with
    the strongest feedback
    */
    public static double feedbackOf(FmVoice data)
    {
        return data.getFeedback() == 0 ? 0.0 : Math.pow(2.0, data.getFeedback() - FmVoice.LAST_FEEDBACK);
    }

    public void setSampleRate(double inSampleRate)
    {
        sampleRate = inSampleRate;
    }

    @Override
    protected void start(FmVoice data, double inPitch, double bend)
    {
        active = true;
        pitch = inPitch;
        added = data.isAdditive();
        feedback = feedbackOf(data);
        last = 0.0;
        lastButOne = 0.0;
        final double frequency = FmSynthesizer.frequencyOf(pitch + bend);
        modulator.start(data.getModulator(), sampleRate, frequency);
        carrier.start(data.getCarrier(), sampleRate, frequency);
        modulatorLevel = modulator.getLevel();
        carrierLevel = carrier.getLevel();
    }

    @Override
    protected void setLoss(double decibels)
    {
        carrier.setLevel(carrierLevel + decibels);
        if ( added ) {
            modulator.setLevel(Math.max(modulatorLevel, decibels));
        }
    }

    @Override
    protected void setBend(double bend)
    {
        final double frequency = FmSynthesizer.frequencyOf(pitch + bend);
        modulator.setFrequency(frequency);
        carrier.setFrequency(frequency);
    }

    @Override
    protected void releaseSound()
    {
        modulator.release();
        carrier.release();
    }

    @Override
    protected void silence()
    {
        active = false;
    }

    @Override
    protected void setPlace(int inPan, boolean inAudible)
    {
        pan = inPan;
        audible = inAudible;
    }

    @Override
    public boolean isActive()
    {
        return active;
    }

    public int getPan()
    {
        return pan;
    }

    public boolean isAudible()
    {
        return audible;
    }

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    /// BORROW: `leftSideRef`, `rightSideRef`: valid during the call.
    public void addTo(double[] leftSideRef, double[] rightSideRef, int samples, double left, double right, double tremolo,
                      double vibrato)
    {
        modulator.startBlock(samples, tremolo);
        carrier.startBlock(samples, tremolo);
        for ( int i = 0; i < samples; i++ ) {
            final double moved = modulator.nextSample((last + lastButOne) * feedback, vibrato);
            lastButOne = last;
            last = moved;
            final double sample = added ? moved + carrier.nextSample(0.0, vibrato) :
                carrier.nextSample(moved * MODULATION_DEPTH, vibrato);
            leftSideRef[i] += sample * left;
            rightSideRef[i] += sample * right;
        }
        if ( carrier.isOff() && (!added || modulator.isOff()) ) {
            active = false;
        }
    }
}
