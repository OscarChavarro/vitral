#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

const Class PcmSound::CLASS = { "PcmSound", &Audio::CLASS };

const Class *
PcmSound::getClass() const
{
    return &CLASS;
}

PcmSound::PcmSound(long inSampleRate, long inChannels, long inBitsPerSample,
                   const ArrayList<unsigned char> &inData)
    : sampleRate(inSampleRate), channels(inChannels), bitsPerSample(inBitsPerSample), data(inData)
{
}

PcmSound *PcmSound::ofChannels(const ArrayList<const PcmSound *> &tracks)
{
    long i;
    long j;
    long k;
    if (tracks.isEmpty())
    {
        throw IllegalArgumentException("PcmSound: no tracks");
    }
    const long rate = tracks.get(0)->getSampleRate();
    const long bits = tracks.get(0)->getBitsPerSample();
    long count = 0;
    long frames = 0;
    for (i = 0; i < tracks.size(); i++)
    {
        /// BORROW: element of `tracks`; valid in this function; never deleted here.
        const PcmSound *trackRef = tracks.get(i);
        if (trackRef->getSampleRate() != rate || trackRef->getBitsPerSample() != bits)
        {
            throw IllegalArgumentException("PcmSound: the tracks have different formats");
        }
        count += trackRef->getChannels();
        frames = Math::max(frames, trackRef->getFrameCount());
    }
    const unsigned char silence = (unsigned char)(bits <= 8 ? 128 : 0);
    ArrayList<unsigned char> bytes;
    bytes.ensureCapacity(frames * count * (bits / 8));
    for (i = 0; i < frames; i++)
    {
        for (j = 0; j < tracks.size(); j++)
        {
            /// BORROW: element of `tracks`; valid in this function; never deleted here.
            const PcmSound *trackRef = tracks.get(j);
            const long size = trackRef->getFrameSize();
            for (k = 0; k < size; k++)
            {
                bytes.add(i < trackRef->getFrameCount() ? trackRef->data.get(i * size + k) : silence);
            }
        }
    }
    return new PcmSound(rate, count, bits, bytes);
}

PcmSound *PcmSound::ofSamples(long sampleRate, long channels, const ArrayList<short> &samples)
{
    ArrayList<unsigned char> bytes;
    long i;
    bytes.ensureCapacity(2 * samples.size());
    for (i = 0; i < samples.size(); i++)
    {
        const int value = samples.get(i);
        bytes.add((unsigned char)(value & 0xFF));
        bytes.add((unsigned char)((value >> 8) & 0xFF));
    }
    return new PcmSound(sampleRate, channels, 16, bytes);
}

PcmSound *PcmSound::extractChannel(long channel) const
{
    const long width = bitsPerSample / 8;
    const long frames = getFrameCount();
    ArrayList<unsigned char> bytes;
    long i;
    long j;
    bytes.ensureCapacity(frames * width);
    for (i = 0; i < frames; i++)
    {
        for (j = 0; j < width; j++)
        {
            bytes.add(data.get(i * getFrameSize() + channel * width + j));
        }
    }
    return new PcmSound(sampleRate, 1, bitsPerSample, bytes);
}

long PcmSound::getSampleRate() const
{
    return sampleRate;
}

long PcmSound::getChannels() const
{
    return channels;
}

long PcmSound::getFrameCount() const
{
    const long frameSize = getFrameSize();
    return frameSize > 0 ? ((long)(data.size())) / frameSize : 0;
}

// C++ port note: the value is counted in doubles, which are exact there, as
// this port has no integers of 64 bits in every compiler
double PcmSound::getSample(long frame, long channel) const
{
    const long width = bitsPerSample / 8;
    const long at = frame * getFrameSize() + channel * width;
    if (width == 1)
    {
        return ((double)data.get(at) - 128.0) / 128.0;
    }
    const double highest = (double)data.get(at + width - 1);
    double value = highest < 128.0 ? highest : highest - 256.0;
    double halfRange = 128.0;
    long i;
    for (i = width - 2; i >= 0; i--)
    {
        value = value * 256.0 + (double)data.get(at + i);
        halfRange *= 256.0;
    }
    return value / halfRange;
}

ArrayList<float> PcmSound::getChannelSamples(long channel) const
{
    ArrayList<float> samples;
    const long count = getFrameCount();
    long i;
    samples.ensureCapacity(count);
    for (i = 0; i < count; i++)
    {
        samples.add((float)getSample(i, channel));
    }
    return samples;
}

String PcmSound::describeFormat() const
{
    String text = String::valueOf(sampleRate);

    text += " Hz, ";
    text += String::valueOf(bitsPerSample);
    text += " bits, ";
    text += nameOfChannels(channels);
    return text;
}
