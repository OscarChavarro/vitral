#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundConverter.h"

const double PcmSoundConverter::SAMPLE_RANGE = 32768.0;

short PcmSoundConverter::sampleAt(const PcmSound &sound, double frame, long channel, long deviceChannels)
{
    const long count = sound.getFrameCount();
    const double whole = Math::floor(frame);
    if (whole >= (double)count)
    {
        return 0;
    }
    const long before = (long)whole;
    const double part = frame - whole;
    double value = channelSample(sound, before, channel, deviceChannels);
    if (part > 0.0 && before + 1 < count)
    {
        value += part * (channelSample(sound, before + 1, channel, deviceChannels) - value);
    }
    const double rounded = Math::floor(value * SAMPLE_RANGE + 0.5);
    return (short)Math::max(-1.0 * SAMPLE_RANGE, Math::min(SAMPLE_RANGE - 1.0, rounded));
}

double PcmSoundConverter::channelSample(const PcmSound &sound, long frame, long channel, long deviceChannels)
{
    const long channels = sound.getChannels();
    if (channels == 1)
    {
        return sound.getSample(frame, 0);
    }
    if (deviceChannels == 1)
    {
        double sum = 0.0;
        long i;
        for (i = 0; i < channels; i++)
        {
            sum += sound.getSample(frame, i);
        }
        return sum / (double)channels;
    }
    return channel < channels ? sound.getSample(frame, channel) : 0.0;
}

// C++ port note: the frames are counted in doubles, which are exact there, as
// this port has no integers of 64 bits in every compiler
PcmSound *PcmSoundConverter::convert(const PcmSound &sound, long sampleRate, long channels)
{
    ArrayList<short> samples;
    if (sound.getSampleRate() <= 0 || sampleRate <= 0)
    {
        return PcmSound::ofSamples(sampleRate, channels, samples);
    }
    const long frames =
        (long)Math::floor((double)sound.getFrameCount() * (double)sampleRate / (double)sound.getSampleRate());
    const double step = (double)sound.getSampleRate() / (double)sampleRate;
    long i;
    samples.ensureCapacity(frames * channels);
    for (i = 0; i < frames; i++)
    {
        long channel;
        for (channel = 0; channel < channels; channel++)
        {
            samples.add(sampleAt(sound, (double)i * step, channel, channels));
        }
    }
    return PcmSound::ofSamples(sampleRate, channels, samples);
}
