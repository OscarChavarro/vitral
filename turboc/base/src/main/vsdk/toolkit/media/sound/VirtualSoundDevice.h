#ifndef __VSDK_VIRTUAL_SOUND_DEVICE__
#define __VSDK_VIRTUAL_SOUND_DEVICE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundMixer.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

/**
A `SoundDevice` that is not a sound card: what its source gives is heard in a
`SoundMixer`, over its channels and with a volume of its own. It is for what
opens a device and gives it its samples, as `MidiSequencer`, when the card is
already open and has other sounds. The card itself is another
`SoundDevice`, the one of the program.

The mixer is not owned, and has to be open before this device: the sample rate
and the periods are the ones of the mixer, whatever `open` asks for.

C++ port of Java's `vsdk.toolkit.media.sound.VirtualSoundDevice`.
*/
class VirtualSoundDevice : public SoundDevice, public SoundSource
{
  private:
    /// BORROW: mixer of the caller; must outlive this object; never deleted here.
    SoundMixer &mixer;
    /// The source, not owned, or NULL when the device is closed
    /// BORROW: source of the caller; must live until `close`; null when closed; never deleted here.
    SoundSource *sourceRef;
    /**
    The format of the mixer when the device was opened: to ask for it again
    would take the lock of the mixer, which its thread has while it waits for
    the one of the source
    */
    long sampleRate;
    int framesPerPeriod;
    int volume;

    VirtualSoundDevice(const VirtualSoundDevice &other);
    VirtualSoundDevice &operator=(const VirtualSoundDevice &other);

  public:
    explicit VirtualSoundDevice(SoundMixer &inMixer);
    virtual ~VirtualSoundDevice();

    /**
    The volume of the source, from 0 to SoundMixer::MAX_VOLUME (the default)
    */
    void setVolume(int inVolume);

    /**
    FALSE when the mixer is closed or the source is not stereo
    */
    /// BORROW: `inSourceRef`: source of the caller; must live until `close`; never deleted here.
    virtual BOOLEAN open(long rate, int channels, int periodFrames, SoundSource *inSourceRef);
    virtual void close();
    virtual BOOLEAN isOpen() const;
    virtual long getSampleRate() const;
    virtual int getChannels() const;
    virtual int getFramesPerPeriod() const;

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void fill(short *samplesRef, int frames);

    /**
    As the mixer: it is heard with sounds that start while they are heard
    */
    virtual BOOLEAN isLive() const;
};

#endif
