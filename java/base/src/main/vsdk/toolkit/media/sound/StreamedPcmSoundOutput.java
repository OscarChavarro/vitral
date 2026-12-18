package vsdk.toolkit.media.sound;

import java.util.concurrent.atomic.AtomicLong;

/**
Plays one `PcmSound` on a `SoundDevice`: the device is opened near the format
of the sound when it starts, and asks this source for the samples, which are
converted to the real format of the device.

- The bits: the device takes 16 bits; a sample of 8 or 16 bits is exact.
- The sample rate: when the device has another one, each sample is
  interpolated between the two nearest ones of the sound.
- The channels: a mono sound goes to every channel of the device, a mono
  device has the mean of the channels of the sound, and otherwise each channel
  goes to its own, the ones that the sound does not have being silent.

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

    private static final double SAMPLE_RANGE = 32768.0;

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

    @Override
    public void fill(short[] samples, int frames)
    {
        final int channels = device.getChannels();
        final double step = (double)sound.getSampleRate() / device.getSampleRate();
        final long given = framesGiven.get();
        int at = 0;
        for ( int i = 0; i < frames; i++ ) {
            final double frame = firstFrame + (given + i) * step;
            for ( int channel = 0; channel < channels; channel++ ) {
                samples[at] = toInt16(sampleAt(frame, channel, channels));
                at++;
            }
        }
        framesGiven.addAndGet(frames);
    }

    private static short toInt16(double value)
    {
        return (short)Math.max(-SAMPLE_RANGE, Math.min(SAMPLE_RANGE - 1.0, Math.floor(value * SAMPLE_RANGE + 0.5)));
    }

    /**
    The sample of a channel of the device at a frame of the sound, maybe
    between two of them; 0 after the end
    */
    private double sampleAt(double frame, int channel, int deviceChannels)
    {
        final int count = sound.getFrameCount();
        final double whole = Math.floor(frame);
        if ( whole >= count ) {
            return 0.0;
        }
        final int before = (int)whole;
        final double part = frame - whole;
        final double value = channelSample(before, channel, deviceChannels);
        if ( part <= 0.0 || before + 1 >= count ) {
            return value;
        }
        return value + part * (channelSample(before + 1, channel, deviceChannels) - value);
    }

    private double channelSample(int frame, int channel, int deviceChannels)
    {
        final int channels = sound.getChannels();
        if ( channels == 1 ) {
            return sound.getSample(frame, 0);
        }
        if ( deviceChannels == 1 ) {
            double sum = 0.0;
            for ( int i = 0; i < channels; i++ ) {
                sum += sound.getSample(frame, i);
            }
            return sum / channels;
        }
        return channel < channels ? sound.getSample(frame, channel) : 0.0;
    }
}
