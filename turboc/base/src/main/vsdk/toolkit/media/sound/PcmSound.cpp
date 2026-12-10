#include "vsdk/toolkit/media/sound/PcmSound.h"

PcmSound::PcmSound(long inSampleRate, long inChannels, long inBitsPerSample,
                   const ArrayList<unsigned char> &inData)
    : sampleRate(inSampleRate), channels(inChannels), bitsPerSample(inBitsPerSample), data(inData)
{
}

long PcmSound::getFrameCount() const
{
    const long frameSize = channels * bitsPerSample / 8;
    return frameSize > 0 ? ((long)(data.size())) / frameSize : 0;
}
