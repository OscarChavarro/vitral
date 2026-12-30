#ifndef __VSDK_ALSA_STATUS__
#define __VSDK_ALSA_STATUS__

#include <alsa/asoundlib.h>

/**
How many frames are between the program and the card, and at which time of
`java::System::nanoTime` (the monotonic clock of the system) that was true
*/
class AlsaStatus
{
  private:
    /// A time of the library farther than this from now is not of the same clock
    static constexpr long long LARGEST_AGE = 1000000000LL;

    long long nanoTime;
    long long delayFrames;
    bool running;

  public:
    AlsaStatus();

    /**
    Asks for times of the monotonic clock. A device that can not give them still
    works: false only when it takes no parameter at all.
    */
    /// BORROW: `handleRef`, `parametersRef`: valid during the call; never deleted here.
    static bool enableTimestamps(snd_pcm_t *handleRef, snd_pcm_sw_params_t *parametersRef);

    /**
    Reads the state of an open device; false when it does not tell it
    */
    /// BORROW: `handleRef`: valid during the call; never deleted here.
    bool read(snd_pcm_t *handleRef);
    long long getNanoTime() const;

    /**
    In an output, the frames that will be heard before the next one that is
    written. In an input, the ones recorded that were not read.
    */
    long long getDelayFrames() const;
    bool isRunning() const;
};

#endif
