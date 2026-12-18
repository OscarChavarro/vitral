#ifndef __VSDK_PCM_SOUND_OUTPUT__
#define __VSDK_PCM_SOUND_OUTPUT__

#include "vsdk/toolkit/common/VSDK.h"

/**
Where one `PcmSound` is heard, from a position to its end: what a
`PcmSoundPlayer` needs from a platform. It knows nothing of pauses or
states, which are the player's.

C++ port of Java's `vsdk.toolkit.media.sound.PcmSoundOutput`.
C++ port note: this port has no audio devices yet, so its only output is
`SilentPcmSoundOutput`.
*/
class PcmSoundOutput
{
  public:
    virtual ~PcmSoundOutput();

    /**
    Starts to play from a position, in seconds, up to the end. False when the
    platform can not play it.
    */
    virtual BOOLEAN start(double seconds) = 0;

    /**
    Stops playing; nothing happens when it does not play
    */
    virtual void stop() = 0;

    /**
    Whether it plays: FALSE once the end of the sound was heard, also before
    `stop`
    */
    virtual BOOLEAN isPlaying() const = 0;

    /**
    What is heard now, in seconds from the start of the sound, while it plays
    */
    virtual double getPosition() const = 0;

    /**
    Stops playing and frees the resources of the platform
    */
    virtual void dispose() = 0;
};

#endif
