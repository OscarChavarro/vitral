#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

const double FmSynthesizerVoice::MODULATION_DEPTH = 4.0;

FmSynthesizerVoice::FmSynthesizerVoice()
    : modulator(), carrier(), active(FALSE), released(FALSE), channel(0), key(0), velocity(0), pitch(0.0),
      feedback(0.0), added(FALSE), modulatorLevel(0.0), carrierLevel(0.0), last(0.0), lastButOne(0.0), order(0)
{
}

void FmSynthesizerVoice::start(const FmVoice &data, int inChannel, int inKey, int inVelocity, double inPitch,
                               double bend, double sampleRate, long inOrder)
{
    active = TRUE;
    released = FALSE;
    channel = inChannel;
    key = inKey;
    velocity = inVelocity;
    pitch = inPitch;
    order = inOrder;
    added = data.isAdditive();
    // The strongest feedback moves the phase as much as the sum of the last two samples of the modulator
    feedback = data.getFeedback() == 0 ? 0.0 : Math::pow(2.0, data.getFeedback() - FmVoice::LAST_FEEDBACK);
    last = 0.0;
    lastButOne = 0.0;
    const double frequency = FmSynthesizer::frequencyOf(pitch + bend);
    modulator.start(data.getModulator(), sampleRate, frequency);
    carrier.start(data.getCarrier(), sampleRate, frequency);
    modulatorLevel = modulator.getLevel();
    carrierLevel = carrier.getLevel();
}

void FmSynthesizerVoice::setLoss(double decibels)
{
    carrier.setLevel(carrierLevel + decibels);
    if (added)
    {
        modulator.setLevel(Math::max(modulatorLevel, decibels));
    }
}

void FmSynthesizerVoice::setBend(double bend)
{
    const double frequency = FmSynthesizer::frequencyOf(pitch + bend);
    modulator.setFrequency(frequency);
    carrier.setFrequency(frequency);
}

void FmSynthesizerVoice::release()
{
    released = TRUE;
    modulator.release();
    carrier.release();
}

void FmSynthesizerVoice::silence()
{
    active = FALSE;
}

void FmSynthesizerVoice::addTo(double *leftSide, double *rightSide, int samples, double left, double right,
                               double tremolo, double vibrato)
{
    long i;
    modulator.startBlock(samples, tremolo);
    carrier.startBlock(samples, tremolo);
    for (i = 0; i < samples; i++)
    {
        const double moved = modulator.nextSample((last + lastButOne) * feedback, vibrato);
        lastButOne = last;
        last = moved;
        const double sample =
            added ? moved + carrier.nextSample(0.0, vibrato) : carrier.nextSample(moved * MODULATION_DEPTH, vibrato);
        leftSide[i] += sample * left;
        rightSide[i] += sample * right;
    }
    if (carrier.isOff() && (!added || modulator.isOff()))
    {
        active = FALSE;
    }
}
