package vsdk.toolkit.media.sound;

import java.io.Serial;
import java.util.ArrayList;

/**
A digitized sound in memory, the uncompressed `Audio`, as a wave file (WAV)
keeps it: linear PCM samples at a sample rate, in frames of one sample for
each channel, one after the other. The samples of 8 bits are unsigned (128
is the silence), and the wider ones (16, 24 and 32 bits) are signed and
little endian.

The bytes are as the devices and the files take them (`getData`). Whoever
needs numbers takes the samples from -1 to 1 (`getSample`,
`getChannelSamples`), which do not depend on the bits of a sample. A sound
of several tracks is made of mono ones with `ofChannels`, and
`extractChannel` gives one of them back.
*/
public class PcmSound extends Audio
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20261218L;

    private final int sampleRate;
    private final int channels;
    private final int bitsPerSample;
    private final byte[] data;

    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes.
    The sound keeps the array, without a copy.
    */
    public PcmSound(int inSampleRate, int inChannels, int inBitsPerSample, byte[] inData)
    {
        sampleRate = inSampleRate;
        channels = inChannels;
        bitsPerSample = inBitsPerSample;
        data = inData;
    }

    /**
    The sound whose channels are the ones of some sounds, in their order: two
    mono sounds give a stereo one. They have the same sample rate and the same
    bits per sample, or an IllegalArgumentException is thrown; the shorter
    ones are followed by silence.
    */
    /// OWN (return): new object; the caller holds it.
    public static PcmSound ofChannels(ArrayList<PcmSound> tracks)
    {
        if ( tracks.isEmpty() ) {
            throw new IllegalArgumentException("PcmSound: no tracks");
        }
        final int rate = tracks.get(0).getSampleRate();
        final int bits = tracks.get(0).getBitsPerSample();
        int count = 0;
        int frames = 0;
        /// BORROW: element of `tracks`; valid in this method.
        for ( PcmSound trackRef : tracks ) {
            if ( trackRef.getSampleRate() != rate || trackRef.getBitsPerSample() != bits ) {
                throw new IllegalArgumentException("PcmSound: the tracks have different formats");
            }
            count += trackRef.getChannels();
            frames = Math.max(frames, trackRef.getFrameCount());
        }
        final int width = bits / 8;
        final byte[] bytes = new byte[frames * count * width];
        int at = 0;
        for ( int i = 0; i < frames; i++ ) {
            /// BORROW: element of `tracks`; valid in this method.
            for ( PcmSound trackRef : tracks ) {
                final int size = trackRef.getFrameSize();
                for ( int j = 0; j < size; j++ ) {
                    bytes[at] = i < trackRef.getFrameCount() ? trackRef.data[i * size + j] : silenceOf(bits);
                    at++;
                }
            }
        }
        return new PcmSound(rate, count, bits, bytes);
    }

    /**
    A sound of 16 bits made of its samples, one for each channel in each frame
    */
    /// OWN (return): new object; the caller holds it.
    public static PcmSound ofSamples(int sampleRate, int channels, short[] samples)
    {
        final byte[] bytes = new byte[2 * samples.length];
        for ( int i = 0; i < samples.length; i++ ) {
            bytes[2 * i] = (byte)samples[i];
            bytes[2 * i + 1] = (byte)(samples[i] >> 8);
        }
        return new PcmSound(sampleRate, channels, 16, bytes);
    }

    private static byte silenceOf(int bits)
    {
        return bits <= 8 ? (byte)128 : 0;
    }

    /**
    One channel, from 0, as a mono sound
    */
    /// OWN (return): new object; the caller holds it.
    public PcmSound extractChannel(int channel)
    {
        final int width = bitsPerSample / 8;
        final int frames = getFrameCount();
        final byte[] bytes = new byte[frames * width];
        for ( int i = 0; i < frames; i++ ) {
            System.arraycopy(data, i * getFrameSize() + channel * width, bytes, i * width, width);
        }
        return new PcmSound(sampleRate, 1, bitsPerSample, bytes);
    }

    @Override
    public int getSampleRate()
    {
        return sampleRate;
    }

    @Override
    public int getChannels()
    {
        return channels;
    }

    public int getBitsPerSample()
    {
        return bitsPerSample;
    }

    /**
    The bytes of a frame
    */
    public int getFrameSize()
    {
        return channels * bitsPerSample / 8;
    }

    @Override
    public int getFrameCount()
    {
        final int frameSize = getFrameSize();
        return frameSize > 0 ? data.length / frameSize : 0;
    }

    /**
    The bytes of the samples, the array of the sound itself
    */
    public byte[] getData()
    {
        return data;
    }

    @Override
    public int getSizeInBytes()
    {
        return data.length + 3 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
    }

    /**
    A sample, from -1 to 1: its value over half the range of its bits
    */
    public double getSample(int frame, int channel)
    {
        final int width = bitsPerSample / 8;
        final int at = frame * getFrameSize() + channel * width;
        if ( width == 1 ) {
            return ((data[at] & 0xFF) - 128) / 128.0;
        }
        long value = data[at + width - 1];
        for ( int i = width - 2; i >= 0; i-- ) {
            value = value * 256 + (data[at + i] & 0xFF);
        }
        double halfRange = 128.0;
        for ( int i = 1; i < width; i++ ) {
            halfRange *= 256.0;
        }
        return value / halfRange;
    }

    /**
    The samples of one channel, from -1 to 1
    */
    public float[] getChannelSamples(int channel)
    {
        final float[] samples = new float[getFrameCount()];
        for ( int i = 0; i < samples.length; i++ ) {
            samples[i] = (float)getSample(i, channel);
        }
        return samples;
    }

    /**
    The format in words: `11025 Hz, 8 bits, mono`
    */
    public String describeFormat()
    {
        return sampleRate + " Hz, " + bitsPerSample + " bits, " + nameOfChannels(channels);
    }
}
