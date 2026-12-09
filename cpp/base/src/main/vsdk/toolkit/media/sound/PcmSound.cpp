#include "vsdk/toolkit/media/sound/PcmSound.h"

PcmSound::PcmSound(int inSampleRate, int inChannels, int inBitsPerSample,
                   const java::ArrayList<unsigned char> &inData)
    : sampleRate(inSampleRate), channels(inChannels), bitsPerSample(inBitsPerSample), data(inData)
{
}

int PcmSound::getFrameCount() const
{
    const int frameSize = channels * bitsPerSample / 8;
    return frameSize > 0 ? static_cast<int>(data.size()) / frameSize : 0;
}
