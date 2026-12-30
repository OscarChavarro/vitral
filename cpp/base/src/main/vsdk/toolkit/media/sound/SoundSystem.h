#ifndef __VSDK_SOUND_SYSTEM__
#define __VSDK_SOUND_SYSTEM__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/SoundDeviceDescription.h"

class SoundCaptureDevice;
class SoundDevice;

/**
One of the interfaces to the sound hardware of a computer (ALSA, Core Audio...):
which outputs and inputs it has, and how to make the device of each one. Each
library of a platform gives its own, and a program may have several.
`LoopbackSoundSystem` has no hardware.
*/
class SoundSystem
{
  public:
    virtual ~SoundSystem();

    /**
    A short name for messages and options: `alsa`
    */
    virtual java::String getName() const = 0;
    virtual java::ArrayList<SoundDeviceDescription> getOutputs() const = 0;
    virtual java::ArrayList<SoundDeviceDescription> getInputs() const = 0;

    /**
    The device of an id, closed, owned by the caller. The id may be one that is
    not in the list, when the platform understands it: `open` tells whether it
    exists.
    */
    /// OWN (return): new object; the caller deletes it.
    virtual SoundDevice *createOutput(const java::String &deviceId) = 0;
    /// OWN (return): new object; the caller deletes it.
    virtual SoundCaptureDevice *createInput(const java::String &deviceId) = 0;
};

#endif
