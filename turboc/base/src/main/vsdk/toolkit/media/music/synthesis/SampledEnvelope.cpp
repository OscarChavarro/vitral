#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"

const double SampledEnvelope::SILENCE = 96.0;
const double SampledEnvelope::UNHEARD = 72.0;

/// The decibels of a second of an envelope that is not heard as one
static const double AT_ONCE = 60000.0;
/// A release without a click
static const double RELEASE_SPEED = 1000.0;

SampledEnvelope::SampledEnvelope(const double *inLevelsRef, const double *inSpeedsRef, BOOLEAN inHeld) : held(inHeld)
{
    int i;

    for (i = 0; i < LEVELS; i++)
    {
        levels[i] = inLevelsRef[i];
        speeds[i] = inSpeedsRef[i];
    }
}

SampledEnvelope SampledEnvelope::flat()
{
    const double flatLevels[LEVELS] = {0.0, 0.0, 0.0, SILENCE, SILENCE, SILENCE};
    const double flatSpeeds[LEVELS] = {AT_ONCE, AT_ONCE, AT_ONCE, RELEASE_SPEED, RELEASE_SPEED, RELEASE_SPEED};
    return SampledEnvelope(flatLevels, flatSpeeds, TRUE);
}

SampledEnvelope SampledEnvelope::withHold(BOOLEAN inHeld) const
{
    return SampledEnvelope(levels, speeds, inHeld);
}
