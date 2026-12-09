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
    int sampleRate;
    int channels;
    int bitsPerSample;
    java::ArrayList<unsigned char> data;

  public:
    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes
    */
    PcmSound(int inSampleRate, int inChannels, int inBitsPerSample, const java::ArrayList<unsigned char> &inData);

    int getSampleRate() const;
    int getChannels() const;
    int getBitsPerSample() const;
    int getFrameCount() const;
    const java::ArrayList<unsigned char> &getData() const;
};

/**
Frames per second
*/
inline int PcmSound::getSampleRate() const
{
    return sampleRate;
}

inline int PcmSound::getChannels() const
{
    return channels;
}

inline int PcmSound::getBitsPerSample() const
{
    return bitsPerSample;
}

/**
The bytes of the samples
*/
inline const java::ArrayList<unsigned char> &PcmSound::getData() const
{
    return data;
}

#endif
