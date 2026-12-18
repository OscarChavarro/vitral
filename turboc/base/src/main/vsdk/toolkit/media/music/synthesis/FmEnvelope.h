#ifndef __VSDK_FM_ENVELOPE__
#define __VSDK_FM_ENVELOPE__

#include "vsdk/toolkit/common/VSDK.h"

/**
How the sound of an `FmOperator` starts and ends: it grows at the attack rate
to its maximum, falls at the decay rate to the sustain level, and, when the key
is released, falls to silence at the release rate. The rates go from 0, which
does not move, to 15, the fastest one, as the ones of the chips of the OPL
family: each one is twice as fast as the one before.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmEnvelope`.
*/
class FmEnvelope
{
  private:
    int attackRate;
    int decayRate;
    double sustainLevel;
    int releaseRate;
    BOOLEAN held;
    BOOLEAN scaledByPitch;

  public:
    // Only used by ArrayList
    FmEnvelope();

    /**
    @param inSustainLevel in decibels under the maximum
    @param inHeld whether it stays at the sustain level while the key is pressed; if not, it goes on with the release
    @param inScaledByPitch whether the rates grow much with the pitch, as the ones of a string; they grow a little in
    any case
    */
    FmEnvelope(int inAttackRate, int inDecayRate, double inSustainLevel, int inReleaseRate, BOOLEAN inHeld,
               BOOLEAN inScaledByPitch);

    int getAttackRate() const;

    int getDecayRate() const;

    double getSustainLevel() const;

    int getReleaseRate() const;

    BOOLEAN isHeld() const;

    BOOLEAN isScaledByPitch() const;
};

inline int FmEnvelope::getAttackRate() const
{
    return attackRate;
}

inline int FmEnvelope::getDecayRate() const
{
    return decayRate;
}

inline double FmEnvelope::getSustainLevel() const
{
    return sustainLevel;
}

inline int FmEnvelope::getReleaseRate() const
{
    return releaseRate;
}

inline BOOLEAN FmEnvelope::isHeld() const
{
    return held;
}

inline BOOLEAN FmEnvelope::isScaledByPitch() const
{
    return scaledByPitch;
}

#endif
