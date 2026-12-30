#ifndef __VSDK_SOUND_RESAMPLER__
#define __VSDK_SOUND_RESAMPLER__

#include "java/util/ArrayList.txx"

class PcmSound;

/**
Changes the sample rate of a sound with a band-limited interpolation: a sinc
under a window of Blackman, which is also the low-pass filter when the rate goes
down. It keeps the shape of an attack, so it is the one for sounds that are
measured; `PcmSoundConverter` interpolates linearly, which is faster and enough to
listen.
*/
class SoundResampler
{
  private:
    /// The zeros of the sinc at each side
    static constexpr int ZEROS = 24;

  public:
    static java::ArrayList<float> resample(const java::ArrayList<float> &samples, double sampleRate,
                                           double newSampleRate);

    /**
    The sound at another rate, of 16 bits and with its channels, owned by the
    caller
    */
    /// OWN (return): new object; the caller deletes it.
    static PcmSound *resample(const PcmSound &sound, int newSampleRate);
};

#endif
