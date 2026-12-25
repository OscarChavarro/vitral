#ifndef __VSDK_FM_SYNTHESIZER_VOICE__
#define __VSDK_FM_SYNTHESIZER_VOICE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

class FmVoice;

/**
A note of `FmSynthesizer`, played with one of the voices of its instrument

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmSynthesizerVoice`.
*/
class FmSynthesizerVoice : public FmPlayedVoice
{
  public:
    /// The turns that a modulator at its maximum moves the phase of its carrier
    static const double MODULATION_DEPTH;

  private:
    FmSynthesizerOperator modulator;
    FmSynthesizerOperator carrier;
    BOOLEAN active;
    double sampleRate;
    int pan;
    BOOLEAN audible;
    /// The semitones from the key to what sounds, without the bend
    double pitch;
    double feedback;
    /// Whether both operators are heard
    BOOLEAN added;
    double modulatorLevel;
    double carrierLevel;
    double last;
    double lastButOne;

  public:
    FmSynthesizerVoice();

    /**
    The part of the sum of the last two samples of the modulator that moves its
    own phase, in turns: all of it with the strongest feedback
    */
    static double feedbackOf(const FmVoice &data);

    void setSampleRate(double inSampleRate);

    virtual void start(const FmVoice &data, double inPitch, double bend);

    virtual void setLoss(double decibels);

    virtual void setBend(double bend);

    virtual void releaseSound();

    virtual void silence();

    virtual void setPlace(int inPan, BOOLEAN inAudible);

    virtual BOOLEAN isActive() const;

    int getPan() const;

    BOOLEAN isAudible() const;

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    /// BORROW: `leftSideRef`, `rightSideRef`: valid during the call; never deleted here.
    void addTo(double *leftSideRef, double *rightSideRef, int samples, double left, double right, double tremolo,
               double vibrato);
};

inline BOOLEAN FmSynthesizerVoice::isActive() const
{
    return active;
}

inline int FmSynthesizerVoice::getPan() const
{
    return pan;
}

inline BOOLEAN FmSynthesizerVoice::isAudible() const
{
    return audible;
}

#endif
