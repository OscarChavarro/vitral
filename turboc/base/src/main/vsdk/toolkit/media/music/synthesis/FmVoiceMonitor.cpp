#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.h"

static const int STEPS_PER_SECOND = 1000;
static const double LONGEST_ADVANCE = 0.25;

FmVoiceMonitor::FmVoiceMonitor()
    : modulator(), carrier(), additive(FALSE), active(FALSE), released(FALSE), pressedSeconds(0.0), releasedSeconds(0.0)
{
}

void FmVoiceMonitor::start(const FmInstrument &instrument, int voice, int key)
{
    const FmVoice &data = instrument.getVoice(voice);
    const double frequency = FmSynthesizer::frequencyOf(FmSynthesizer::pitchOf(instrument, voice, key));
    modulator.start(data.getModulator(), STEPS_PER_SECOND, frequency);
    carrier.start(data.getCarrier(), STEPS_PER_SECOND, frequency);
    additive = data.isAdditive();
    active = TRUE;
    released = FALSE;
    pressedSeconds = 0.0;
    releasedSeconds = 0.0;
}

void FmVoiceMonitor::release()
{
    released = TRUE;
    modulator.release();
    carrier.release();
}

void FmVoiceMonitor::stop()
{
    active = FALSE;
}

void FmVoiceMonitor::advance(double seconds)
{
    int i;

    const double advanced = Math::min(seconds, LONGEST_ADVANCE);
    const int steps = (int)Math::round(advanced * STEPS_PER_SECOND);
    for (i = 0; active && i < steps; i++)
    {
        modulator.startBlock(1, 0.0);
        carrier.startBlock(1, 0.0);
        active = !carrier.isOff() || (additive && !modulator.isOff());
    }
    if (released)
    {
        releasedSeconds += advanced;
    }
    else
    {
        pressedSeconds += advanced;
    }
}

double FmVoiceMonitor::getModulatorLoss() const
{
    return modulator.getLoss();
}

double FmVoiceMonitor::getCarrierLoss() const
{
    return carrier.getLoss();
}
