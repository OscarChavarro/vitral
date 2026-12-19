#ifndef __VSDK_SAMPLED_ENVELOPE_CURVE__
#define __VSDK_SAMPLED_ENVELOPE_CURVE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

class SampledEnvelope;

/**
How loud a note with a `SampledEnvelope` is while its key is pressed for a while and then released, to draw it

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledEnvelopeCurve`.
*/
class SampledEnvelopeCurve
{
  private:
    ArrayList<double> losses;

  public:
    /**
    @param pressed the seconds that the key is pressed
    @param released the seconds shown after them
    @param endsWithKey whether the release of the key is heard
    */
    SampledEnvelopeCurve(const SampledEnvelope &envelope, double pressed, double released, BOOLEAN endsWithKey,
                         int points);

    int getPointCount() const;

    /**
    The decibels that are lost, up to SampledEnvelope::SILENCE
    @param point from the press of the key, the first one, to the end of the release, the last one
    */
    double getLoss(int point) const;
};

#endif
