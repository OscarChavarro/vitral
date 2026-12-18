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

String PcmSound::describeFormat() const
{
    String text = String::valueOf(sampleRate);

    text += " Hz, ";
    text += String::valueOf(bitsPerSample);
    text += " bits, ";
    text += nameOfChannels(channels);
    return text;
}
