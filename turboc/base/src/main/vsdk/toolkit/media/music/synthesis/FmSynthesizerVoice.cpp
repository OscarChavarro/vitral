#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

const double FmSynthesizerVoice::MODULATION_DEPTH = 4.0;

FmSynthesizerVoice::FmSynthesizerVoice()
    : modulator(), carrier(), active(FALSE), sampleRate(1.0), pan(GeneralMidi::CENTERED_PAN), audible(TRUE), pitch(0.0),
      feedback(0.0), added(FALSE), modulatorLevel(0.0), carrierLevel(0.0), last(0.0), lastButOne(0.0)
{
}

double FmSynthesizerVoice::feedbackOf(const FmVoice &data)
{
    return data.getFeedback() == 0 ? 0.0 : Math::pow(2.0, data.getFeedback() - FmVoice::LAST_FEEDBACK);
}

void FmSynthesizerVoice::setSampleRate(double inSampleRate)
{
    sampleRate = inSampleRate;
}

void FmSynthesizerVoice::start(const FmVoice &data, double inPitch, double bend)
{
    active = TRUE;
    pitch = inPitch;
    added = data.isAdditive();
    feedback = feedbackOf(data);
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

void FmSynthesizerVoice::releaseSound()
{
    modulator.release();
    carrier.release();
}

void FmSynthesizerVoice::silence()
{
    active = FALSE;
}

void FmSynthesizerVoice::setPlace(int inPan, BOOLEAN inAudible)
{
    pan = inPan;
    audible = inAudible;
}

void FmSynthesizerVoice::addTo(double *leftSideRef, double *rightSideRef, int samples, double left, double right,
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
        leftSideRef[i] += sample * left;
        rightSideRef[i] += sample * right;
    }
    if (carrier.isOff() && (!added || modulator.isOff()))
    {
        active = FALSE;
    }
}
