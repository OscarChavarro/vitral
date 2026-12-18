#ifndef __VSDK_PCM_SOUND__
#define __VSDK_PCM_SOUND__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/Audio.h"

/**
A digitized sound in memory, the uncompressed `Audio`, as a wave file (WAV)
keeps it: linear PCM samples at a sample rate, in frames of one sample for
each channel, one after the other. The samples of 8 bits are unsigned (128 is
the silence), and the wider ones are signed and little endian.

C++ port of Java's `vsdk.toolkit.media.sound.PcmSound`.
C++ port note: this port has no audio devices, so the samples as numbers and
the sounds of several tracks of the other ports are not here.
*/
class PcmSound : public Audio
{
  private:
    long sampleRate;
    long channels;
    long bitsPerSample;
    ArrayList<unsigned char> data;

  public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes
    */
    PcmSound(long inSampleRate, long inChannels, long inBitsPerSample, const ArrayList<unsigned char> &inData);

    virtual long getSampleRate() const;
    virtual long getChannels() const;
    long getBitsPerSample() const;

    /**
    The bytes of a frame
    */
    long getFrameSize() const;
    virtual long getFrameCount() const;
    const ArrayList<unsigned char> &getData() const;

    /**
    The format in words: `11025 Hz, 8 bits, mono`
    */
    String describeFormat() const;
};

inline long PcmSound::getBitsPerSample() const
{
    return bitsPerSample;
}

inline long PcmSound::getFrameSize() const
{
    return channels * bitsPerSample / 8;
}

/**
The bytes of the samples
*/
inline const ArrayList<unsigned char> &PcmSound::getData() const
{
    return data;
}

#endif
