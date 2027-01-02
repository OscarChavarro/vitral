#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/ImpulseResponse.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundConvolver.h"

constexpr int SoundConvolver::HALF_WIDTH;
constexpr double SoundConvolver::NANOSECONDS;
constexpr double SoundConvolver::SAMPLE_RANGE;
constexpr double SoundConvolver::WHOLE_FRAME_TOLERANCE;

double SoundConvolver::kernelAt(double distance)
{
    const double width = static_cast<double>(HALF_WIDTH);
    if (distance <= -width || distance >= width)
    {
        return 0.0;
    }
    const double angle = java::Math::PI * distance;
    const double sinc = java::Math::abs(distance) < WHOLE_FRAME_TOLERANCE ? 1.0 : java::Math::sin(angle) / angle;
    const double window = 0.42 + 0.5 * java::Math::cos(angle / width) + 0.08 * java::Math::cos(2.0 * angle / width);
    return sinc * window;
}

void SoundConvolver::addDelayed(const java::ArrayList<float> &samples, double delay, double gain,
                                java::ArrayList<double> &mixed)
{
    const double nearest = java::Math::floor(delay + 0.5);
    if (java::Math::abs(delay - nearest) < WHOLE_FRAME_TOLERANCE)
    {
        const long start = static_cast<long>(nearest);
        for (long i = 0; i < samples.size(); i++)
        {
            mixed.set(start + i, mixed.get(start + i) + gain * static_cast<double>(samples.get(i)));
        }
        return;
    }
    const long whole = static_cast<long>(java::Math::floor(delay));
    const double fraction = delay - static_cast<double>(whole);
    for (int k = 1 - HALF_WIDTH; k <= HALF_WIDTH; k++)
    {
        const double weight = gain * kernelAt(static_cast<double>(k) - fraction);
        const long start = whole + k;
        for (long i = start < 0 ? -start : 0; i < samples.size(); i++)
        {
            mixed.set(start + i, mixed.get(start + i) + weight * static_cast<double>(samples.get(i)));
        }
    }
}

java::ArrayList<double> SoundConvolver::convolve(const java::ArrayList<float> &samples, int sampleRate,
                                                 const ImpulseResponse &response)
{
    const double framesPerNanosecond = static_cast<double>(sampleRate) / NANOSECONDS;
    const long tail =
        static_cast<long>(static_cast<double>(response.getLongestDelay()) * framesPerNanosecond) + HALF_WIDTH + 1;
    java::ArrayList<double> mixed;
    for (long i = 0; i < samples.size() + tail; i++)
    {
        mixed.add(0.0);
    }
    for (int tap = 0; tap < response.getTapCount(); tap++)
    {
        addDelayed(samples, static_cast<double>(response.getDelay(tap)) * framesPerNanosecond, response.getGain(tap),
                   mixed);
    }
    return mixed;
}

PcmSound *SoundConvolver::convolve(const PcmSound &sound, const ImpulseResponse &response, double &peak)
{
    const int channels = sound.getChannels();
    java::ArrayList<short> samples;
    peak = 0.0;
    for (int channel = 0; channel < channels; channel++)
    {
        const java::ArrayList<double> mixed =
            convolve(sound.getChannelSamples(channel), sound.getSampleRate(), response);
        for (long i = channel == 0 ? 0 : mixed.size() * channels; i < mixed.size() * channels; i++)
        {
            samples.add(0);
        }
        for (long i = 0; i < mixed.size(); i++)
        {
            const double value = mixed.get(i);
            peak = java::Math::max(peak, java::Math::abs(value));
            const double scaled = java::Math::floor(value * SAMPLE_RANGE + 0.5);
            samples.set(i * channels + channel, static_cast<short>(java::Math::max(
                                                    -SAMPLE_RANGE, java::Math::min(SAMPLE_RANGE - 1.0, scaled))));
        }
    }
    return PcmSound::ofSamples(sound.getSampleRate(), channels, samples);
}
