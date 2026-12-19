#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelopeState.h"

SampledEnvelopeState::SampledEnvelopeState()
    : envelope(SampledEnvelope::flat()), loss(SampledEnvelope::SILENCE), level(0), released(FALSE), ended(TRUE)
{
}

void SampledEnvelopeState::start(const SampledEnvelope &inEnvelope)
{
    envelope = inEnvelope;
    loss = SampledEnvelope::SILENCE;
    level = 0;
    released = FALSE;
    ended = FALSE;
}

void SampledEnvelopeState::release()
{
    if (!released)
    {
        released = TRUE;
        level = Math::max(level, (int)SampledEnvelope::RELEASED_LEVEL);
    }
}

void SampledEnvelopeState::advance(double seconds)
{
    double left = seconds;
    while (level < SampledEnvelope::LEVELS && left > 0.0)
    {
        if (envelope.isHeld() && !released && level > SampledEnvelope::HELD_LEVEL)
        {
            return;
        }
        const double way = envelope.getLevel(level) - loss;
        const double reach = envelope.getSpeed(level) * left;
        if (Math::abs(way) > reach)
        {
            loss += way > 0.0 ? reach : -reach;
            // A release that does not move would never end
            ended = ended || (released && reach == 0.0);
            return;
        }
        left -= way == 0.0 ? 0.0 : Math::abs(way) / envelope.getSpeed(level);
        loss = envelope.getLevel(level);
        level++;
    }
    if (level >= SampledEnvelope::LEVELS && (released || loss >= SampledEnvelope::UNHEARD))
    {
        ended = TRUE;
    }
}
