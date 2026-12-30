#ifndef __VSDK_IMPULSE_RESPONSE__
#define __VSDK_IMPULSE_RESPONSE__

#include "java/util/ArrayList.txx"

/**
What a listener receives when a source gives one impulse, as a list of taps:
each one is the impulse that arrives by one path, with its delay and its gain.
In [FUNK1998] a path of length L has a delay L / c and a gain that falls with
L and with each reflection.

The delays are in nanoseconds and do not depend on a sample rate. A source
heard through it is given by `SoundConvolver`.
*/
class ImpulseResponse
{
  private:
    class Tap
    {
      private:
        long long delay;
        double gain;

      public:
        Tap();
        Tap(long long inDelay, double inGain);
        long long getDelay() const;
        double getGain() const;
    };

    java::ArrayList<Tap> taps;

  public:
    ImpulseResponse();

    /**
    Throws java::IllegalArgumentException when the delay is negative
    */
    void addTap(long long delay, double gain);
    int getTapCount() const;
    long long getDelay(int tap) const;
    double getGain(int tap) const;

    /**
    The longest delay, 0 without taps
    */
    long long getLongestDelay() const;
};

inline ImpulseResponse::Tap::Tap() : delay(0), gain(0.0)
{
}

inline ImpulseResponse::Tap::Tap(long long inDelay, double inGain) : delay(inDelay), gain(inGain)
{
}

inline long long ImpulseResponse::Tap::getDelay() const
{
    return delay;
}

inline double ImpulseResponse::Tap::getGain() const
{
    return gain;
}

#endif
