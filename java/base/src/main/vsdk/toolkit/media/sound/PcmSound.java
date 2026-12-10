package vsdk.toolkit.media.sound;

import java.util.ArrayList;

/**
A digitized sound, as a wave file (WAV) keeps it: linear PCM samples at a
sample rate, in frames of one sample for each channel, one after the other.
The samples of 8 bits are unsigned (128 is the silence), and the wider ones
are signed and little endian. The bytes are unsigned, from 0 to 255.
*/
public class PcmSound
{
    private final int sampleRate;
    private final int channels;
    private final int bitsPerSample;
    private final ArrayList<Integer> data;

    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes
    */
    public PcmSound(int inSampleRate, int inChannels, int inBitsPerSample, ArrayList<Integer> inData)
    {
        sampleRate = inSampleRate;
        channels = inChannels;
        bitsPerSample = inBitsPerSample;
        data = new ArrayList<Integer>(inData);
    }

    /**
    Frames per second
    */
    public int getSampleRate()
    {
        return sampleRate;
    }

    public int getChannels()
    {
        return channels;
    }

    public int getBitsPerSample()
    {
        return bitsPerSample;
    }

    public int getFrameCount()
    {
        final int frameSize = channels * bitsPerSample / 8;
        return frameSize > 0 ? data.size() / frameSize : 0;
    }

    /**
    The bytes of the samples
    */
    public ArrayList<Integer> getData()
    {
        return data;
    }
}
