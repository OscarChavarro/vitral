package vsdk.toolkit.media.sound;

/**
The sound card of a platform, open with a format of its own, which asks a
`SoundSource` for the samples while they are heard, in a thread of the
device. Each adapter gives one: `JavaSoundDevice` (`awt`), and in C++
`AlsaSoundDevice` (`alsa`) and `CoreAudioSoundDevice` (`coreaudio`).
*/
public interface SoundDevice
{
    /**
    Opens the device near a format, in periods of some frames, and starts to
    ask the source. False when there is no device or it does not take the
    format. The real format is the one of `getSampleRate`, `getChannels` and
    `getFramesPerPeriod`, known before the source is asked the first time.
    */
    /// BORROW: `sourceRef`: source of the caller; must live until `close`.
    boolean open(int sampleRate, int channels, int framesPerPeriod, SoundSource sourceRef);

    /**
    Stops asking the source and closes the device. When it returns, the
    source is not being asked.
    */
    void close();

    /**
    Whether it asks the source: false also when the device failed after it was
    open, until it is closed
    */
    boolean isOpen();

    int getSampleRate();

    int getChannels();

    int getFramesPerPeriod();
}
