package vsdk.toolkit.media.sound;

/**
Converts a `PcmSound` to the format that a `SoundDevice` or a `SoundMixer`
takes: 16 bits, and the sample rate and the channels of the device.

- The bits: a sample of 8 or 16 bits is exact.
- The sample rate: each sample is interpolated between the two nearest ones
  of the sound.
- The channels: a mono sound goes to every channel, a mono device has the
  mean of the channels of the sound, and otherwise each channel goes to its
  own, the ones that the sound does not have being silent.
*/
public final class PcmSoundConverter
{
    private static final double SAMPLE_RANGE = 32768.0;

    private PcmSoundConverter()
    {
    }

    /**
    The sample of 16 bits of a channel of a device with some channels, at a
    frame of the sound that may be between two of them; 0 after the end
    */
    public static short sampleAt(PcmSound sound, double frame, int channel, int deviceChannels)
    {
        final int count = sound.getFrameCount();
        final double whole = Math.floor(frame);
        if ( whole >= count ) {
            return 0;
        }
        final int before = (int)whole;
        final double part = frame - whole;
        double value = channelSample(sound, before, channel, deviceChannels);
        if ( part > 0.0 && before + 1 < count ) {
            value += part * (channelSample(sound, before + 1, channel, deviceChannels) - value);
        }
        return (short)Math.max(-SAMPLE_RANGE, Math.min(SAMPLE_RANGE - 1.0, Math.floor(value * SAMPLE_RANGE + 0.5)));
    }

    private static double channelSample(PcmSound sound, int frame, int channel, int deviceChannels)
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

    /**
    The whole sound in another format, of 16 bits; without samples when a
    sample rate is not positive
    */
    /// OWN (return): new object; the caller holds it.
    public static PcmSound convert(PcmSound sound, int sampleRate, int channels)
    {
        if ( sound.getSampleRate() <= 0 || sampleRate <= 0 ) {
            return PcmSound.ofSamples(sampleRate, channels, new short[0]);
        }
        final int frames = (int)((long)sound.getFrameCount() * sampleRate / sound.getSampleRate());
        final double step = (double)sound.getSampleRate() / sampleRate;
        final short[] samples = new short[frames * channels];
        int at = 0;
        for ( int i = 0; i < frames; i++ ) {
            for ( int channel = 0; channel < channels; channel++ ) {
                samples[at] = sampleAt(sound, i * step, channel, channels);
                at++;
            }
        }
        return PcmSound.ofSamples(sampleRate, channels, samples);
    }
}
