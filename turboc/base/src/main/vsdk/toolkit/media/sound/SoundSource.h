#ifndef __VSDK_SOUND_SOURCE__
#define __VSDK_SOUND_SOURCE__

#include "vsdk/toolkit/common/VSDK.h"

/**
What gives its samples to a `SoundDevice` while they are heard: one sound, or
a mixer of several ones (`SoundMixer`)

C++ port of Java's `vsdk.toolkit.media.sound.SoundSource`.
*/
class SoundSource
{
  public:
    virtual ~SoundSource();

    /**
    Writes the next frames, of signed samples of 16 bits, one for each channel
    of the device, one after the other. It is called from the thread of the
    device, and has to write every sample, 0 for the silence.
    */
    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void fill(short *samplesRef, int frames) = 0;

    /**
    Whether what it gives depends on what happens while it is heard, as the
    sounds of a game: it is asked as late as possible, so that they are heard
    soon. A sound that is known whole is not live, the default: the device may
    take as much of it as it wants when it starts, so that nothing is lost.
    */
    virtual BOOLEAN isLive() const;
};

#endif
