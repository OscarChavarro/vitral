package vsdk.toolkit.media.music.synthesis;

/**
Follows the envelopes of the two operators of a voice in a note, without its sound, so that a view shows them while a
synthesizer plays the note in another thread
*/
public final class FmVoiceMonitor
{
    private static final int STEPS_PER_SECOND = 1000;
    private static final double LONGEST_ADVANCE = 0.25;

    private final FmSynthesizerOperator modulator;
    private final FmSynthesizerOperator carrier;
    private boolean additive;
    private boolean active;
    private boolean released;
    /// The seconds since the key was pressed, and since it was released
    private double pressedSeconds;
    private double releasedSeconds;

    public FmVoiceMonitor()
    {
        modulator = new FmSynthesizerOperator();
        carrier = new FmSynthesizerOperator();
        additive = false;
        active = false;
        released = false;
        pressedSeconds = 0.0;
        releasedSeconds = 0.0;
    }

    /**
    @param voice 0 for the first voice and 1 for the second one
    */
    public void start(FmInstrument instrument, int voice, int key)
    {
        final FmVoice data = instrument.getVoice(voice);
        final double frequency = FmSynthesizer.frequencyOf(FmSynthesizer.pitchOf(instrument, voice, key));
        modulator.start(data.getModulator(), STEPS_PER_SECOND, frequency);
        carrier.start(data.getCarrier(), STEPS_PER_SECOND, frequency);
        additive = data.isAdditive();
        active = true;
        released = false;
        pressedSeconds = 0.0;
        releasedSeconds = 0.0;
    }

    public void release()
    {
        released = true;
        modulator.release();
        carrier.release();
    }

    public void stop()
    {
        active = false;
    }

    /**
    Goes on with the note. A pause of who calls it is not seen as a jump of the note
    */
    public void advance(double seconds)
    {
        final double advanced = Math.min(seconds, LONGEST_ADVANCE);
        final int steps = (int)Math.round(advanced * STEPS_PER_SECOND);
        for ( int i = 0; active && i < steps; i++ ) {
            modulator.startBlock(1, 0.0);
            carrier.startBlock(1, 0.0);
            active = !carrier.isOff() || additive && !modulator.isOff();
        }
        if ( released ) {
            releasedSeconds += advanced;
        }
        else {
            pressedSeconds += advanced;
        }
    }

    /**
    Whether the note is heard still
    */
    public boolean isActive()
    {
        return active;
    }

    public boolean isReleased()
    {
        return released;
    }

    public double getPressedSeconds()
    {
        return pressedSeconds;
    }

    public double getReleasedSeconds()
    {
        return releasedSeconds;
    }

    /**
    The decibels of the modulator under the maximum, up to FmSynthesizerOperator.SILENCE
    */
    public double getModulatorLoss()
    {
        return modulator.getLoss();
    }

    public double getCarrierLoss()
    {
        return carrier.getLoss();
    }
}
