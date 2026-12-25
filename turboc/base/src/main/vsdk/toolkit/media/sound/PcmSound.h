#ifndef __VSDK_PCM_SOUND__
#define __VSDK_PCM_SOUND__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/Audio.h"

/**
A digitized sound in memory, the uncompressed `Audio`, as a wave file (WAV)
keeps it: linear PCM samples at a sample rate, in frames of one sample for
each channel, one after the other. The samples of 8 bits are unsigned (128 is
the silence), and the wider ones (16, 24 and 32 bits) are signed and little
endian.

The bytes are as the devices and the files take them (`getData`). Whoever
needs numbers takes the samples from -1 to 1 (`getSample`,
`getChannelSamples`), which do not depend on the bits of a sample. A sound of
several tracks is made of mono ones with `ofChannels`, and `extractChannel`
gives one of them back.

C++ port of Java's `vsdk.toolkit.media.sound.PcmSound`.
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
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    data has whole frames: a multiple of channels * bitsPerSample / 8 bytes
    */
    PcmSound(long inSampleRate, long inChannels, long inBitsPerSample, const ArrayList<unsigned char> &inData);

    /**
    The sound whose channels are the ones of some sounds, in their order, owned
    by the caller: two mono sounds give a stereo one. They have the same sample
    rate and the same bits per sample, or an IllegalArgumentException is
    thrown; the shorter ones are followed by silence.
    */
    /// OWN (return): new object; the caller deletes it.
    static PcmSound *ofChannels(const ArrayList<const PcmSound *> &tracks);

    /**
    A sound of 16 bits made of its samples, one for each channel in each
    frame, owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    static PcmSound *ofSamples(long sampleRate, long channels, const ArrayList<short> &samples);

    /**
    One channel, from 0, as a mono sound, owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    PcmSound *extractChannel(long channel) const;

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
    A sample, from -1 to 1: its value over half the range of its bits
    */
    double getSample(long frame, long channel) const;

    /**
    The samples of one channel, from -1 to 1
    */
    ArrayList<float> getChannelSamples(long channel) const;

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
