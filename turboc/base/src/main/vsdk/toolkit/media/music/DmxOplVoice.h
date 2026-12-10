#ifndef __VSDK_DMX_OPL_VOICE__
#define __VSDK_DMX_OPL_VOICE__

#include "vsdk/toolkit/media/music/DmxOplOperator.h"

/**
A voice of an instrument of DMX: the two operators of a channel of the OPL chip, the feedback and connection of the
channel, and the offset of its notes
*/
class DmxOplVoice
{
  private:
    DmxOplOperator modulator;
    long feedback;
    DmxOplOperator carrier;
    long baseNoteOffset;

  public:
    DmxOplVoice();
    DmxOplVoice(const DmxOplOperator &inModulator, long inFeedback, const DmxOplOperator &inCarrier,
                long inBaseNoteOffset);

    const DmxOplOperator &getModulator() const;
    long getFeedback() const;
    const DmxOplOperator &getCarrier() const;
    long getBaseNoteOffset() const;
};

/**
A silent voice, for the lists
*/
inline DmxOplVoice::DmxOplVoice()
    : modulator(), feedback(0), carrier(), baseNoteOffset(0)
{
}

inline DmxOplVoice::DmxOplVoice(const DmxOplOperator &inModulator, long inFeedback, const DmxOplOperator &inCarrier,
                                long inBaseNoteOffset)
    : modulator(inModulator), feedback(inFeedback), carrier(inCarrier), baseNoteOffset(inBaseNoteOffset)
{
}

inline const DmxOplOperator &DmxOplVoice::getModulator() const
{
    return modulator;
}

/**
The register 0xC0 of the channel: the feedback and the connection of the operators
*/
inline long DmxOplVoice::getFeedback() const
{
    return feedback;
}

inline const DmxOplOperator &DmxOplVoice::getCarrier() const
{
    return carrier;
}

/**
The semitones added to the notes played with the voice (signed)
*/
inline long DmxOplVoice::getBaseNoteOffset() const
{
    return baseNoteOffset;
}

#endif
