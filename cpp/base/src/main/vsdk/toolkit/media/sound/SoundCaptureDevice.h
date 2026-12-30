#ifndef __VSDK_SOUND_CAPTURE_DEVICE__
#define __VSDK_SOUND_CAPTURE_DEVICE__

class SoundSink;

/**
A microphone or another input of a sound card, open with a format of its own,
which gives a `SoundSink` the samples as they are recorded, in a thread of the
device. It is the counterpart of `SoundDevice`.
*/
class SoundCaptureDevice
{
  public:
    /// A device closes itself when it is destroyed
    virtual ~SoundCaptureDevice();

    /**
    Opens the device near a format, in periods of some frames, and starts to
    give the samples to the sink, which is not owned. False when there is no
    device or it does not take the format. The real format is known before the
    sink is called the first time.
    */
    /// BORROW: `sinkRef`: sink of the caller; must live until `close`; never deleted here.
    virtual bool open(int sampleRate, int channels, int framesPerPeriod, SoundSink *sinkRef) = 0;

    /**
    When it returns, the sink is not being called
    */
    virtual void close() = 0;

    /**
    False also when the device failed after it was open, until it is closed
    */
    virtual bool isOpen() const = 0;
    virtual int getSampleRate() const = 0;
    virtual int getChannels() const = 0;
    virtual int getFramesPerPeriod() const = 0;

    /**
    The frames that were recorded and not given since the device was opened,
    as the program did not take them in time
    */
    virtual long long getLostFrameCount() const = 0;
};

#endif
