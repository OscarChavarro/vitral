package vsdk.toolkit.media.music.synthesis;

/**
A note of `FmSynthesizer`, played with one of the voices of its instrument
*/
public class FmSynthesizerVoice
{
    /// The turns that a modulator at its maximum moves the phase of its carrier
    public static final double MODULATION_DEPTH = 4.0;

    private final FmSynthesizerOperator modulator;
    private final FmSynthesizerOperator carrier;
    private boolean active;
    private boolean released;
    private int channel;
    private int key;
    private int velocity;
    /// The semitones from the key to what sounds, without the bend
    private double pitch;
    private double feedback;
    /// Whether both operators are heard
    private boolean added;
    private double modulatorLevel;
    private double carrierLevel;
    private double last;
    private double lastButOne;
    /// The order in which the notes started
    private int order;

    public FmSynthesizerVoice()
    {
        modulator = new FmSynthesizerOperator();
        carrier = new FmSynthesizerOperator();
        active = false;
        released = false;
        channel = 0;
        key = 0;
        velocity = 0;
        pitch = 0.0;
        feedback = 0.0;
        added = false;
        modulatorLevel = 0.0;
        carrierLevel = 0.0;
        last = 0.0;
        lastButOne = 0.0;
        order = 0;
    }

    /**
    The part of the sum of the last two samples of the modulator that moves its own phase, in turns: all of it with
    the strongest feedback
    */
    public static double feedbackOf(FmVoice data)
    {
        return data.getFeedback() == 0 ? 0.0 : Math.pow(2.0, data.getFeedback() - FmVoice.LAST_FEEDBACK);
    }

    /**
    Starts a note
    @param inPitch the key that sounds, with the part of a semitone of the tuning of the voice
    @param bend the semitones of the pitch bend of the channel
    */
    public void start(FmVoice data, int inChannel, int inKey, int inVelocity, double inPitch, double bend,
                      double sampleRate, int inOrder)
    {
        active = true;
        released = false;
        channel = inChannel;
        key = inKey;
        velocity = inVelocity;
        pitch = inPitch;
        order = inOrder;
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

    /**
    The decibels that the velocity and the channel take from the note: from the
    operators that are heard, since the level of a modulator is the color of the
    sound. The modulator that is heard loses the greater of its level and this
    loss, not both, as the sound driver of Doom does.
    */
    public void setLoss(double decibels)
    {
        carrier.setLevel(carrierLevel + decibels);
        if ( added ) {
            modulator.setLevel(Math.max(modulatorLevel, decibels));
        }
    }

    public void setBend(double bend)
    {
        final double frequency = FmSynthesizer.frequencyOf(pitch + bend);
        modulator.setFrequency(frequency);
        carrier.setFrequency(frequency);
    }

    public void release()
    {
        released = true;
        modulator.release();
        carrier.release();
    }

    public void silence()
    {
        active = false;
    }

    public boolean isActive()
    {
        return active;
    }

    public boolean isReleased()
    {
        return released;
    }

    public int getChannel()
    {
        return channel;
    }

    public int getKey()
    {
        return key;
    }

    public int getVelocity()
    {
        return velocity;
    }

    public int getOrder()
    {
        return order;
    }

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    public void addTo(double[] leftSide, double[] rightSide, int samples, double left, double right, double tremolo,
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
            leftSide[i] += sample * left;
            rightSide[i] += sample * right;
        }
        if ( carrier.isOff() && (!added || modulator.isOff()) ) {
            active = false;
        }
    }
}
