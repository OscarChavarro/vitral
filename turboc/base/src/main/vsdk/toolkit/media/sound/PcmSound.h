#ifndef __VSDK_PCM_SOUND__
#define __VSDK_PCM_SOUND__

#include "java/util/ArrayList.txx"

/**
A digitized sound, as a wave file (WAV) keeps it: linear PCM samples at a
sample rate, in frames of one sample for each channel, one after the other.
The samples of 8 bits are unsigned (128 is the silence), and the wider ones
are signed and little endian.
*/
class PcmSound
{
  private:
    long sampleRate;
    long channels;
    long bitsPerSample;
    ArrayList<unsigned char> data;

  public:
    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes
    */
    PcmSound(long inSampleRate, long inChannels, long inBitsPerSample, const ArrayList<unsigned char> &inData);

    long getSampleRate() const;
    long getChannels() const;
    long getBitsPerSample() const;
    long getFrameCount() const;
    const ArrayList<unsigned char> &getData() const;
};

/**
Frames per second
*/
inline long PcmSound::getSampleRate() const
{
    return sampleRate;
}

inline long PcmSound::getChannels() const
{
    return channels;
}

inline long PcmSound::getBitsPerSample() const
{
    return bitsPerSample;
}

/**
The bytes of the samples
*/
inline const ArrayList<unsigned char> &PcmSound::getData() const
{
    return data;
}

#endif
