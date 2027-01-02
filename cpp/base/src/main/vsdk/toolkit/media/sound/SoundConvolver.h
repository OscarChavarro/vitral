#ifndef __VSDK_SOUND_CONVOLVER__
#define __VSDK_SOUND_CONVOLVER__

#include "java/util/ArrayList.txx"

class ImpulseResponse;
class PcmSound;

/**
A sound heard through an `ImpulseResponse`: the sum of the copies of the sound
that each tap delays and scales (their convolution). It is done before the sound
is played, never in the thread of a device.

A delay that is not a whole number of frames is given with a sinc of
2 * HALF_WIDTH frames under a window of Blackman. The part of it that would be
before the start of the sound is left out, so a tap that is not a whole number
of frames should have a delay of at least HALF_WIDTH frames; a whole one is
exact.
*/
class SoundConvolver
{
  public:
    static constexpr int HALF_WIDTH = 16;

  private:
    static constexpr double NANOSECONDS = 1.0e9;
    static constexpr double SAMPLE_RANGE = 32768.0;
    /// Two delays nearer than this, in frames, are the same
    static constexpr double WHOLE_FRAME_TOLERANCE = 1.0e-6;

    static double kernelAt(double distance);
    static void addDelayed(const java::ArrayList<float> &samples, double delay, double gain,
                           java::ArrayList<double> &mixed);

  public:
    /**
    The samples of one channel through the response, without limit of range. The result is longer than the
    sound by the longest delay and the width of the sinc.
    */
    static java::ArrayList<double> convolve(const java::ArrayList<float> &samples, int sampleRate,
                                            const ImpulseResponse &response);

    /**
    The sound through the response, of 16 bits and with the rate and the
    channels of the sound, owned by the caller. What goes over the range of the
    samples is saturated; `peak` is the largest absolute value before that, from
    0, with 1 as the end of the range.
    */
    /// OWN (return): new object; the caller deletes it.
    static PcmSound *convolve(const PcmSound &sound, const ImpulseResponse &response, double &peak);
};

#endif
