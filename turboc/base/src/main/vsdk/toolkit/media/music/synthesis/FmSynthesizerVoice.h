#ifndef __VSDK_FM_SYNTHESIZER_VOICE__
#define __VSDK_FM_SYNTHESIZER_VOICE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

class FmVoice;

/**
A note of `FmSynthesizer`, played with one of the voices of its instrument

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmSynthesizerVoice`.
*/
class FmSynthesizerVoice
{
  public:
    /// The turns that a modulator at its maximum moves the phase of its carrier
    static const double MODULATION_DEPTH;

  private:
    FmSynthesizerOperator modulator;
    FmSynthesizerOperator carrier;
    BOOLEAN active;
    BOOLEAN released;
    int channel;
    int key;
    int velocity;
    /// The semitones from the key to what sounds, without the bend
    double pitch;
    double feedback;
    /// Whether both operators are heard
    BOOLEAN added;
    double modulatorLevel;
    double carrierLevel;
    double last;
    double lastButOne;
    /// The order in which the notes started
    long order;

  public:
    FmSynthesizerVoice();

    /**
    The part of the sum of the last two samples of the modulator that moves its
    own phase, in turns: all of it with the strongest feedback
    */
    static double feedbackOf(const FmVoice &data);

    /**
    Starts a note
    @param inPitch the key that sounds, with the part of a semitone of the tuning of the voice
    @param bend the semitones of the pitch bend of the channel
    */
    void start(const FmVoice &data, int inChannel, int inKey, int inVelocity, double inPitch, double bend,
               double sampleRate, long inOrder);

    /**
    The decibels that the velocity and the channel take from the note: from the
    operators that are heard, since the level of a modulator is the color of the
    sound. The modulator that is heard loses the greater of its level and this
    loss, not both, as the sound driver of Doom does.
    */
    void setLoss(double decibels);

    void setBend(double bend);

    void release();

    void silence();

    BOOLEAN isActive() const;

    BOOLEAN isReleased() const;

    int getChannel() const;

    int getKey() const;

    int getVelocity() const;

    long getOrder() const;

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    void addTo(double *leftSide, double *rightSide, int samples, double left, double right, double tremolo,
               double vibrato);
};

inline BOOLEAN FmSynthesizerVoice::isActive() const
{
    return active;
}

inline BOOLEAN FmSynthesizerVoice::isReleased() const
{
    return released;
}

inline int FmSynthesizerVoice::getChannel() const
{
    return channel;
}

inline int FmSynthesizerVoice::getKey() const
{
    return key;
}

inline int FmSynthesizerVoice::getVelocity() const
{
    return velocity;
}

inline long FmSynthesizerVoice::getOrder() const
{
    return order;
}

#endif
