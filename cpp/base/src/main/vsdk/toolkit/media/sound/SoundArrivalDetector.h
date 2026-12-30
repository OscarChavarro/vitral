#ifndef __VSDK_SOUND_ARRIVAL_DETECTOR__
#define __VSDK_SOUND_ARRIVAL_DETECTOR__

#include "java/util/ArrayList.txx"

/**
Finds where a known sound arrives in a recording, by their correlation: the
place at which the recording resembles the sound the most, with a precision
finer than a frame. Both have the same sample rate.

The low frequencies, which move slowly and tell little about the time, are
reduced in both before.
*/
class SoundArrivalDetector
{
  public:
    class Arrival
    {
      private:
        double frame;
        double gain;
        double likeness;

      public:
        Arrival();
        Arrival(double inFrame, double inGain, double inLikeness);

        /**
        The place of the start of the sound in the recording
        */
        double getFrame() const;

        /**
        How strong it is, over the known sound
        */
        double getGain() const;

        /**
        The correlation over the energies of both, from 0 (nothing in common)
        to 1 (the same shape)
        */
        double getLikeness() const;
    };

  private:
    static constexpr double EMPHASIS = 0.95;

    /// BORROW: `leftRef`, `rightRef`: valid during the call; never deleted here.
    static double productOf(const double *leftRef, const double *rightRef, long length);
    static java::ArrayList<double> emphasize(const java::ArrayList<float> &samples);

  public:
    /**
    The strongest arrivals, at most `maximum`, from the strongest one. No two
    are nearer than `separation` frames. A sound with parts that resemble each
    other gives weaker false arrivals around the real ones.
    */
    static java::ArrayList<Arrival> find(const java::ArrayList<float> &recording,
                                         const java::ArrayList<float> &sound, int maximum, long separation);
};

#endif
