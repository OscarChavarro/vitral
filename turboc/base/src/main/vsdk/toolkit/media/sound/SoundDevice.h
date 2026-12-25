#ifndef __VSDK_SOUND_DEVICE__
#define __VSDK_SOUND_DEVICE__

#include "vsdk/toolkit/common/VSDK.h"

class SoundSource;

/**
The sound card of a platform, open with a format of its own, which asks a
`SoundSource` for the samples while they are heard.

C++ port of Java's `vsdk.toolkit.media.sound.SoundDevice`.
C++ port note: no adapter of this port implements it yet. It is the contract
of the `SoundMixer`, which any program may open on a card of its own.
*/
class SoundDevice
{
  public:
    /// A device closes itself when it is destroyed
    virtual ~SoundDevice();

    /**
    Opens the device near a format, in periods of some frames, and starts to
    ask the source, which is not owned. FALSE when there is no device or it
    does not take the format. The real format is the one of `getSampleRate`,
    `getChannels` and `getFramesPerPeriod`, known before the source is asked
    the first time.
    */
    /// BORROW: `sourceRef`: source of the caller; must live until `close`; never deleted here.
    virtual BOOLEAN open(long sampleRate, int channels, int framesPerPeriod, SoundSource *sourceRef) = 0;

    /**
    Stops asking the source and closes the device. When it returns, the
    source is not being asked.
    */
    virtual void close() = 0;

    /**
    Whether it asks the source: FALSE also when the device failed after it was
    open, until it is closed
    */
    virtual BOOLEAN isOpen() const = 0;

    virtual long getSampleRate() const = 0;
    virtual int getChannels() const = 0;
    virtual int getFramesPerPeriod() const = 0;
};

#endif
