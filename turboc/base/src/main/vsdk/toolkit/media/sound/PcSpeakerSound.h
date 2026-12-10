#ifndef __VSDK_PC_SPEAKER_SOUND__
#define __VSDK_PC_SPEAKER_SOUND__

#include "java/util/ArrayList.txx"

/**
A sound of the PC speaker, as the DMX sound library of the Doom engine plays it (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): one tone for each 1/140 of a second, 0 for the silence and from 1 to 127
an index in the table of frequencies of DMX.
*/
class PcSpeakerSound
{
  public:
    /// The tones of a second
    enum { TONES_PER_SECOND = 140 };

  private:
    ArrayList<unsigned char> tones;

  public:
    explicit PcSpeakerSound(const ArrayList<unsigned char> &inTones);

    long getLength() const;
    long getTone(long index) const;
    const ArrayList<unsigned char> &getTones() const;
};

inline PcSpeakerSound::PcSpeakerSound(const ArrayList<unsigned char> &inTones)
    : tones(inTones)
{
}

/**
The number of tones
*/
inline long PcSpeakerSound::getLength() const
{
    return ((long)(tones.size()));
}

inline long PcSpeakerSound::getTone(long index) const
{
    return tones.get(index);
}

inline const ArrayList<unsigned char> &PcSpeakerSound::getTones() const
{
    return tones;
}

#endif
