#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"

FmOperator::FmOperator()
    : envelope(), waveform(FmWaveform::SINE), frequencyFactor(1.0), level(0.0), levelScaling(0.0), tremolo(FALSE),
      vibrato(FALSE)
{
}

FmOperator::FmOperator(const FmEnvelope &inEnvelope, FmWaveform inWaveform, double inFrequencyFactor, double inLevel,
                       double inLevelScaling, BOOLEAN inTremolo, BOOLEAN inVibrato)
    : envelope(inEnvelope), waveform(inWaveform), frequencyFactor(inFrequencyFactor), level(inLevel),
      levelScaling(inLevelScaling), tremolo(inTremolo), vibrato(inVibrato)
{
}
