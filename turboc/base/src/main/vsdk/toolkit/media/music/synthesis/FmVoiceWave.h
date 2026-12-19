#ifndef __VSDK_FM_VOICE_WAVE__
#define __VSDK_FM_VOICE_WAVE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

class FmVoice;

/**
The waves of an `FmVoice` in some periods of its note, to see what its modulator and its feedback do to its carrier:
the one of the modulator, with its feedback, the one that the carrier would have alone, and the one that is heard

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmVoiceWave`.
*/
class FmVoiceWave
{
  private:
    ArrayList<double> modulator;
    ArrayList<double> carrier;
    ArrayList<double> sound;

  public:
    /**
    @param modulatorLoss the decibels of the modulator under its maximum, as FmSynthesizerOperator::getLoss gives them
    @param carrierLoss the ones of the carrier
    @param turns the periods of the note
    */
    FmVoiceWave(const FmVoice &voice, double modulatorLoss, double carrierLoss, int turns, int samplesPerTurn);

    /**
    The waves with both operators at the top of their envelopes
    */
    static FmVoiceWave atTheTop(const FmVoice &voice, int turns, int samplesPerTurn);

    int getSampleCount() const;

    double getModulator(int index) const;

    double getCarrier(int index) const;

    /**
    What is heard, from -1 to 1, or from -2 to 2 when both operators are heard
    */
    double getSound(int index) const;
};

#endif
