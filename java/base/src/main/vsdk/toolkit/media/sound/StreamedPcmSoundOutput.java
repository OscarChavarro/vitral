package vsdk.toolkit.media.sound;

import java.util.concurrent.atomic.AtomicLong;

/**
Plays one `PcmSound` on a `SoundDevice`: the device is opened near the format
of the sound when it starts, and asks this source for the samples, which are
converted to the real format of the device (`PcmSoundConverter`).

After the sound there is silence, until the device is closed with `stop`: it
is heard whole because it ends PERIODS_OF_SILENCE periods after its last
sample, when the buffers between the device and the speakers have played it.
*/
public class StreamedPcmSoundOutput implements PcmSoundOutput, SoundSource
{
    /// The periods of a second: how often the device asks for samples
    public static final int PERIODS_PER_SECOND = 50;
    /// The periods given to the device that are not heard yet
    public static final int PERIODS_AHEAD = 2;
    /// The periods of silence after the sound, before it ends
    public static final int PERIODS_OF_SILENCE = 5;

    private final PcmSound sound;
    private final SoundDevice device;
    private boolean started;
    /// Where it started, in frames of the sound
    private double firstFrame;
    /// The frames of the device given to it since it started
    private final AtomicLong framesGiven;

    /**
    The device is of this output, which opens it and closes it
    */
    public StreamedPcmSoundOutput(PcmSound inSound, SoundDevice inDevice)
    {
        sound = inSound;
        device = inDevice;
        started = false;
        firstFrame = 0.0;
        framesGiven = new AtomicLong(0);
    }

    @Override
    public boolean start(double seconds)
    {
        stop();
        final int rate = sound.getSampleRate();
        if ( rate <= 0 ) {
            return false;
        }
        firstFrame = seconds * rate;
        framesGiven.set(0);
        started = device.open(rate, sound.getChannels(), Math.max(1, rate / PERIODS_PER_SECOND), this);
        return started;
    }

    @Override
    public void stop()
    {
        if ( started ) {
            started = false;
            device.close();
        }
    }

    @Override
    public boolean isPlaying()
    {
        if ( !started || !device.isOpen() ) {
            return false;
        }
        final double silence = (double)(PERIODS_OF_SILENCE * device.getFramesPerPeriod()) / device.getSampleRate();
        return getPosition() < sound.getDuration() + silence;
    }

    @Override
    public double getPosition()
    {
        if ( !started ) {
            return 0.0;
        }
        final long ahead = (long)PERIODS_AHEAD * device.getFramesPerPeriod();
        final long heard = Math.max(0L, framesGiven.get() - ahead);
        return firstFrame / sound.getSampleRate() + (double)heard / device.getSampleRate();
    }

    @Override
    public void dispose()
    {
        stop();
    }

    /// BORROW: `samplesRef`: valid during the call.
    @Override
    public void fill(short[] samplesRef, int frames)
    {
        final int channels = device.getChannels();
        final double step = (double)sound.getSampleRate() / device.getSampleRate();
        final long given = framesGiven.get();
        int at = 0;
        for ( int i = 0; i < frames; i++ ) {
            final double frame = firstFrame + (given + i) * step;
            for ( int channel = 0; channel < channels; channel++ ) {
                samplesRef[at] = PcmSoundConverter.sampleAt(sound, frame, channel, channels);
                at++;
            }
        }
        framesGiven.addAndGet(frames);
    }
}
