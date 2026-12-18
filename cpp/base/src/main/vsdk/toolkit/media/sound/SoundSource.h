#ifndef __VSDK_SOUND_SOURCE__
#define __VSDK_SOUND_SOURCE__

/**
What gives its samples to a `SoundDevice` while they are heard: one sound
(`StreamedPcmSoundOutput`), or a mixer of several ones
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
    virtual void fill(short *samples, int frames) = 0;
};

#endif
