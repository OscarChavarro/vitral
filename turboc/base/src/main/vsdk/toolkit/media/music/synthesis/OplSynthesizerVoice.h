#ifndef __VSDK_OPL_SYNTHESIZER_VOICE__
#define __VSDK_OPL_SYNTHESIZER_VOICE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

class FmOperator;
class OplChip;

/**
A note of `OplSynthesizer`: one of the channels of its chip, which it plays by writing its registers

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplSynthesizerVoice`.
C++ port note: it keeps a copy of the voice of its instrument.
*/
class OplSynthesizerVoice : public FmPlayedVoice
{
  private:
    /// BORROW: chip of the synthesizer that has this voice; must outlive it; never deleted here.
    OplChip &chip;
    int place;
    FmVoice data;
    double pitch;
    /// The register of the key without the key, and the one of the connection without the sides
    int blockAndFrequency;
    int connection;
    int sides;
    /// The steps of the level that the note loses
    int loss;
    BOOLEAN heard;

    void writeOperator(const FmOperator &source, BOOLEAN carrier);

    /**
    The frequency of 10 bits in the lowest octave where it fits, which is the one with more precision
    */
    void writePitch(double bend, int key);

    /**
    The OPL2 has one side, which is always heard: there a note without sides has the last level
    */
    void writeLevels();

    void writeSides();

    void writeToChannel(int first, int value);

    void writeToOperator(int first, BOOLEAN carrier, int value);

  public:
    /**
    @param inPlace the channel of the chip
    */
    OplSynthesizerVoice(OplChip &inChip, int inPlace);

    virtual void start(const FmVoice &inData, double inPitch, double bend);

    virtual void releaseSound();

    /**
    It ends in some milliseconds, without a click
    */
    virtual void silence();

    virtual BOOLEAN isActive() const;

    virtual void setBend(double bend);

    virtual void setLoss(double decibels);

    virtual void setPlace(int pan, BOOLEAN audible);
};

#endif
