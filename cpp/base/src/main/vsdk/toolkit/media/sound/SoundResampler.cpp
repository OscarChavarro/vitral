#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/SoundResampler.h"

constexpr int SoundResampler::ZEROS;

java::ArrayList<float> SoundResampler::resample(const java::ArrayList<float> &samples, double sampleRate,
                                                double newSampleRate)
{
    if (sampleRate == newSampleRate)
    {
        return samples;
    }
    const double step = sampleRate / newSampleRate;
    const double cutoff = java::Math::min(1.0, 1.0 / step);
    const double width = static_cast<double>(ZEROS) / cutoff;
    const long size = static_cast<long>(java::Math::floor(static_cast<double>(samples.size()) / step));
    java::ArrayList<float> result;
    for (long i = 0; i < size; i++)
    {
        const double center = static_cast<double>(i) * step;
        const long first = java::Math::max(0L, static_cast<long>(java::Math::floor(center - width)) + 1);
        const long last = java::Math::min(samples.size() - 1L, static_cast<long>(java::Math::floor(center + width)));
        double sum = 0.0;
        for (long k = first; k <= last; k++)
        {
            const double distance = static_cast<double>(k) - center;
            const double angle = java::Math::PI * distance * cutoff;
            const double sinc = java::Math::abs(angle) < 1.0e-9 ? 1.0 : java::Math::sin(angle) / angle;
            const double phase = java::Math::PI * distance / width;
            const double window = 0.42 + 0.5 * java::Math::cos(phase) + 0.08 * java::Math::cos(2.0 * phase);
            sum += sinc * window * static_cast<double>(samples.get(k));
        }
        result.add(static_cast<float>(sum * cutoff));
    }
    return result;
}

PcmSound *SoundResampler::resample(const PcmSound &sound, int newSampleRate)
{
    const double range = 32768.0;
    const int channels = sound.getChannels();
    java::ArrayList<short> samples;
    for (int channel = 0; channel < channels; channel++)
    {
        const java::ArrayList<float> track =
            resample(sound.getChannelSamples(channel), sound.getSampleRate(), newSampleRate);
        while (samples.size() < track.size() * channels)
        {
            samples.add(0);
        }
        for (long i = 0; i < track.size(); i++)
        {
            const double value = java::Math::floor(static_cast<double>(track.get(i)) * range + 0.5);
            samples.set(i * channels + channel,
                        static_cast<short>(java::Math::max(-range, java::Math::min(range - 1.0, value))));
        }
    }
    return PcmSound::ofSamples(newSampleRate, channels, samples);
}
