#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelope.h"

FmEnvelope::FmEnvelope()
    : attackRate(0), decayRate(0), sustainLevel(0.0), releaseRate(0), held(FALSE), scaledByPitch(FALSE)
{
}

FmEnvelope::FmEnvelope(int inAttackRate, int inDecayRate, double inSustainLevel, int inReleaseRate, BOOLEAN inHeld,
                       BOOLEAN inScaledByPitch)
    : attackRate(inAttackRate), decayRate(inDecayRate), sustainLevel(inSustainLevel), releaseRate(inReleaseRate),
      held(inHeld), scaledByPitch(inScaledByPitch)
{
}
