#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundConvolver.h"
#include "vsdk/toolkit/render/auralization/ReceiverSignals.h"

static const double SAMPLE_RANGE = 32768.0;

ReceiverSignals::ReceiverSignals(int channelCount, int sampleRate): sampleRate(sampleRate)
{
    for ( int i = 0; i < channelCount; i++ ) {
        channels.add(java::ArrayList<double>());
    }
}

void
ReceiverSignals::add(int channel, const java::ArrayList<float> &samples, const ImpulseResponse &response)
{
    const java::ArrayList<double> heard = SoundConvolver::convolve(samples, sampleRate, response);
    java::ArrayList<double> &signal = channels.get(channel);
    while ( signal.size() < heard.size() ) {
        signal.add(0.0);
    }
    for ( long i = 0; i < heard.size(); i++ ) {
        signal.set(i, signal.get(i) + heard.get(i));
    }
}

double
ReceiverSignals::getPeakPressure() const
{
    double peak = 0;
    for ( int i = 0; i < channels.size(); i++ ) {
        for ( long j = 0; j < channels.get(i).size(); j++ ) {
            peak = java::Math::max(peak, java::Math::abs(channels.get(i).get(j)));
        }
    }
    return peak;
}

PcmSound *
ReceiverSignals::toSound(double fullScalePressure, long &clippedCount) const
{
    if ( !(fullScalePressure > 0) ) {
        throw java::IllegalArgumentException("The pressure of the full scale has to be positive");
    }
    long frameCount = 0;
    for ( int i = 0; i < channels.size(); i++ ) {
        frameCount = java::Math::max(frameCount, (long)channels.get(i).size());
    }
    clippedCount = 0;
    java::ArrayList<short> samples;
    for ( long i = 0; i < frameCount; i++ ) {
        for ( int j = 0; j < channels.size(); j++ ) {
            const double pressure = i < channels.get(j).size() ? channels.get(j).get(i) : 0.0;
            const double value = java::Math::floor(pressure/fullScalePressure*SAMPLE_RANGE + 0.5);
            const double cut = java::Math::max(-SAMPLE_RANGE, java::Math::min(SAMPLE_RANGE - 1, value));
            clippedCount += value != cut ? 1 : 0;
            samples.add((short)cut);
        }
    }
    return PcmSound::ofSamples(sampleRate, (int)channels.size(), samples);
}
