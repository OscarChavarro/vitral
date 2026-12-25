package vsdk.toolkit.media.music;

import vsdk.toolkit.media.sound.SoundDevice;
import vsdk.toolkit.media.sound.SoundSource;

/**
The `MidiLiveEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens with the first message and asks it for
the samples in its thread
*/
public class MidiLiveSynthesizer implements MidiLiveEngine, SoundSource
{
    public static final int SAMPLE_RATE = 44100;
    public static final int STEREO = 2;
    /// The periods of a second: the shorter they are, the sooner a note is heard
    public static final int PERIODS_PER_SECOND = 100;
    /// The frames of the wave that are kept
    public static final int WAVE_FRAMES = 8192;

    private final MidiSynthesizer synthesizer;
    private final SoundDevice device;
    /// The last samples, around `nextFrame`, where the next one goes
    private final double[] wave;
    private int nextFrame;
    private int sampleRate;
    private boolean playing;

    /**
    The device is of this engine, which opens it and closes it
    */
    public MidiLiveSynthesizer(MidiSynthesizer inSynthesizer, SoundDevice inDevice)
    {
        synthesizer = inSynthesizer;
        device = inDevice;
        wave = new double[WAVE_FRAMES];
        nextFrame = 0;
        sampleRate = SAMPLE_RATE;
        playing = false;
    }

    @Override
    public void processEvent(MidiEvent event)
    {
        if ( !playing || !device.isOpen() ) {
            open();
        }
        give(event);
    }

    private synchronized void give(MidiEvent event)
    {
        synthesizer.processEvent(event);
    }

    private void open()
    {
        synthesizer.reset(SAMPLE_RATE);
        sampleRate = SAMPLE_RATE;
        playing = device.open(SAMPLE_RATE, STEREO, SAMPLE_RATE / PERIODS_PER_SECOND, this);
        // The rate of the device is known only after it is open
        if ( playing && device.getSampleRate() != SAMPLE_RATE ) {
            changeRate(device.getSampleRate());
        }
    }

    private synchronized void changeRate(int rate)
    {
        sampleRate = rate;
        synthesizer.reset(rate);
    }

    @Override
    public void stop()
    {
        if ( playing ) {
            playing = false;
            device.close();
            synthesizer.reset(SAMPLE_RATE);
            for ( int i = 0; i < WAVE_FRAMES; i++ ) {
                wave[i] = 0.0;
            }
        }
    }

    /// BORROW: `samplesRef`: valid during the call.
    @Override
    public synchronized void fill(short[] samplesRef, int frames)
    {
        synthesizer.render(samplesRef, 0, frames);
        for ( int i = 0; i < frames; i++ ) {
            wave[nextFrame] = (samplesRef[2 * i] + samplesRef[2 * i + 1]) / 65536.0;
            nextFrame = (nextFrame + 1) % WAVE_FRAMES;
        }
    }

    @Override
    public boolean isLive()
    {
        return true;
    }

    /// BORROW: `samplesRef`: valid during the call.
    @Override
    public synchronized void readWave(double[] samplesRef)
    {
        for ( int i = 0; i < samplesRef.length; i++ ) {
            final int age = samplesRef.length - i;
            samplesRef[i] = age > WAVE_FRAMES ? 0.0 : wave[(nextFrame + WAVE_FRAMES - age) % WAVE_FRAMES];
        }
    }

    @Override
    public int getSampleRate()
    {
        return sampleRate;
    }
}
