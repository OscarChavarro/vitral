#ifndef __VSDK_SOUND_DEVICE__
#define __VSDK_SOUND_DEVICE__

class SoundSource;
class SoundTimestamp;

/**
The sound card of a platform, open with a format of its own, which asks a
`SoundSource` for the samples while they are heard, in a thread of the
device. Each audio library gives one: `AlsaSoundDevice` (`vitral_alsa`) and
`CoreAudioSoundDevice` (`vitral_coreaudio`); `NativeSoundDevice` makes the one
of the library that the program links.
*/
class SoundDevice
{
  public:
    /// A device closes itself when it is destroyed
    virtual ~SoundDevice();

    /**
    Opens the device near a format, in periods of some frames, and starts to
    ask the source, which is not owned. False when there is no device or it
    does not take the format. The real format is the one of `getSampleRate`,
    `getChannels` and `getFramesPerPeriod`, known before the source is asked
    the first time.
    */
    /// BORROW: `sourceRef`: source of the caller; must live until `close`; never deleted here.
    virtual bool open(int sampleRate, int channels, int framesPerPeriod, SoundSource *sourceRef) = 0;

    /**
    Stops asking the source and closes the device. When it returns, the
    source is not being asked.
    */
    virtual void close() = 0;

    /**
    Whether it asks the source: false also when the device failed after it was
    open, until it is closed
    */
    virtual bool isOpen() const = 0;

    virtual int getSampleRate() const = 0;
    virtual int getChannels() const = 0;
    virtual int getFramesPerPeriod() const = 0;

    /**
    When one of the last frames given to the device is heard, as well as the
    platform knows it: the delay of what is after the card (a monitor, a
    loudspeaker without wires) is not in it. False when the device is closed
    or the platform does not tell; `timestamp` does not change then.
    */
    virtual bool getTimestamp(SoundTimestamp &timestamp) const;

    /**
    The times that the card was left without samples since it was opened: each
    one moves in time what is heard after it. 0 when the platform does not tell.
    */
    virtual long long getUnderrunCount() const;
};

#endif
