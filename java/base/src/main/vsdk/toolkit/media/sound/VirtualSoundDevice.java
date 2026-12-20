package vsdk.toolkit.media.sound;

/**
A `SoundDevice` that is not a sound card: what its source gives is heard in a
`SoundMixer`, over its channels and with a volume of its own. It is for what
opens a device and gives it its samples, as `MidiSequencer`, when the card is
already open and has other sounds. The device of a platform is the one of
`JavaSoundDevice` (`awt`).

The mixer has to be open before this device: the sample rate
and the periods are the ones of the mixer, whatever `open` asks for.
*/
public class VirtualSoundDevice implements SoundDevice, SoundSource
{
    private final SoundMixer mixer;
    /// The source, or null when the device is closed
    private SoundSource source;
    /**
    The format of the mixer when the device was opened: to ask for it again
    would take the lock of the mixer, which its thread has while it waits for
    the one of the source
    */
    private int sampleRate;
    private int framesPerPeriod;
    private int volume;

    public VirtualSoundDevice(SoundMixer inMixer)
    {
        mixer = inMixer;
        volume = SoundMixer.MAX_VOLUME;
    }

    /**
    The volume of the source, from 0 to SoundMixer.MAX_VOLUME (the default)
    */
    public void setVolume(int inVolume)
    {
        mixer.lock();
        try {
            volume = inVolume;
        }
        finally {
            mixer.unlock();
        }
    }

    /**
    False when the mixer is closed or the source is not stereo
    */
    @Override
    public boolean open(int rate, int channels, int periodFrames, SoundSource inSource)
    {
        close();
        if ( !mixer.isOpen() || channels != SoundMixer.STEREO ) {
            return false;
        }
        sampleRate = mixer.getSampleRate();
        framesPerPeriod = mixer.getFramesPerPeriod();
        source = inSource;
        mixer.addEffect(this);
        return true;
    }

    @Override
    public void close()
    {
        if ( source != null ) {
            mixer.removeEffect(this);
            source = null;
        }
    }

    @Override
    public boolean isOpen()
    {
        return source != null;
    }

    @Override
    public int getSampleRate()
    {
        return sampleRate;
    }

    @Override
    public int getChannels()
    {
        return SoundMixer.STEREO;
    }

    @Override
    public int getFramesPerPeriod()
    {
        return framesPerPeriod;
    }

    @Override
    public void fill(short[] samples, int frames)
    {
        source.fill(samples, frames);
        SoundMixer.scale(samples, frames * SoundMixer.STEREO, volume);
    }

    /**
    As the mixer: it is heard with sounds that start while they are heard
    */
    @Override
    public boolean isLive()
    {
        return true;
    }
}
