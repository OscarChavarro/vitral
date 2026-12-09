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
    int feedback;
    DmxOplOperator carrier;
    int baseNoteOffset;

  public:
    DmxOplVoice();
    DmxOplVoice(const DmxOplOperator &inModulator, int inFeedback, const DmxOplOperator &inCarrier,
                int inBaseNoteOffset);

    const DmxOplOperator &getModulator() const;
    int getFeedback() const;
    const DmxOplOperator &getCarrier() const;
    int getBaseNoteOffset() const;
};

/**
A silent voice, for the lists
*/
inline DmxOplVoice::DmxOplVoice()
    : modulator(), feedback(0), carrier(), baseNoteOffset(0)
{
}

inline DmxOplVoice::DmxOplVoice(const DmxOplOperator &inModulator, int inFeedback, const DmxOplOperator &inCarrier,
                                int inBaseNoteOffset)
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
inline int DmxOplVoice::getFeedback() const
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
inline int DmxOplVoice::getBaseNoteOffset() const
{
    return baseNoteOffset;
}

#endif
