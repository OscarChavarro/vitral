#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"

static const double KEYS_OF_OCTAVE = 12.0;
static const double LONGEST_ADVANCE = 0.25;

SampledVoiceMonitor::SampledVoiceMonitor()
    : regionRef(NULL), state(), endingWithKey(TRUE), active(FALSE), released(FALSE), speed(0.0), position(0.0),
      pressedSeconds(0.0), releasedSeconds(0.0)
{
}

BOOLEAN SampledVoiceMonitor::endsWithKey(const SampledRegion &region, BOOLEAN percussion)
{
    return !percussion || region.hasLoop();
}

double SampledVoiceMonitor::speedOf(const SampledRegion &region, int key)
{
    return region.getSampleRate() *
           Math::pow(2.0, (region.pitchOf(key) - region.getRootPitch()) / KEYS_OF_OCTAVE);
}

void SampledVoiceMonitor::start(const SampledRegion &inRegion, int key, BOOLEAN percussion)
{
    regionRef = &inRegion;
    state.start(inRegion.getEnvelope());
    endingWithKey = endsWithKey(inRegion, percussion);
    active = TRUE;
    released = FALSE;
    speed = speedOf(inRegion, key);
    position = 0.0;
    pressedSeconds = 0.0;
    releasedSeconds = 0.0;
}

void SampledVoiceMonitor::release()
{
    released = TRUE;
    if (active && endingWithKey)
    {
        state.release();
    }
}

void SampledVoiceMonitor::stop()
{
    active = FALSE;
}

void SampledVoiceMonitor::advance(double seconds)
{
    const double advanced = Math::min(seconds, LONGEST_ADVANCE);
    if (released)
    {
        releasedSeconds += advanced;
    }
    else
    {
        pressedSeconds += advanced;
    }
    if (!active)
    {
        return;
    }
    state.advance(advanced);
    position += speed * advanced;
    active = !state.isEnded() && (regionRef->hasLoop() || position < regionRef->getSamples().size());
}
