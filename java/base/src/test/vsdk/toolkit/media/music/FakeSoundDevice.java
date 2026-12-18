package vsdk.toolkit.media.music;

import vsdk.toolkit.media.sound.SoundDevice;
import vsdk.toolkit.media.sound.SoundSource;

/**
A device that asks for its samples only when the test says so
*/
public final class FakeSoundDevice implements SoundDevice
{
    private final boolean working;
    private SoundSource source;
    private int framesPerPeriod;

    public FakeSoundDevice(boolean inWorking)
    {
        working = inWorking;
        source = null;
        framesPerPeriod = 0;
    }

    @Override
    public boolean open(int sampleRate, int channels, int inFramesPerPeriod, SoundSource inSource)
    {
        if ( !working ) {
            return false;
        }
        source = inSource;
        framesPerPeriod = inFramesPerPeriod;
        return true;
    }

    @Override
    public void close()
    {
        source = null;
    }

    @Override
    public boolean isOpen()
    {
        return source != null;
    }

    @Override
    public int getSampleRate()
    {
        return 44100;
    }

    @Override
    public int getChannels()
    {
        return 2;
    }

    @Override
    public int getFramesPerPeriod()
    {
        return framesPerPeriod;
    }

    /**
    Asks for some periods, and gives the samples of the last one
    */
    public short[] play(int periods)
    {
        short[] samples = new short[2 * framesPerPeriod];
        for ( int i = 0; i < periods; i++ ) {
            source.fill(samples, framesPerPeriod);
        }
        return samples;
    }
}
