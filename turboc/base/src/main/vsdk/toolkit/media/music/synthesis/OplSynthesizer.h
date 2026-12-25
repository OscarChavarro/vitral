#ifndef __VSDK_OPL_SYNTHESIZER__
#define __VSDK_OPL_SYNTHESIZER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmNotes.h"
#include "vsdk/toolkit/media/music/synthesis/OplChip.h"

class FmInstrumentBank;
class FmPlayedVoice;
class MidiEvent;

/**
A `MidiSynthesizer` that plays the instruments of an `FmInstrumentBank` in an `OplChip`, as the sound driver of a game
does with the chip of a sound card: each note takes one or two of its 18 channels, and the notes, the volumes and the
bends are registers. So it has the sound of the chip, with its steps and its noise, and the limits of it: a channel is
at the left, at the right or at both sides, and the notes that do not fit take the channels of other ones. The chip is
an OPL3, or an OPL2, with 9 channels, 4 waves and one side.

The chip gives its samples at its own rate, and they are interpolated to the one of the device. `FmSynthesizer` plays
the same instruments with the waves and the envelopes of the mathematics, with more voices and any pan.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplSynthesizer`.
C++ port note: it keeps a copy of the bank, and owns its voices.
*/
class OplSynthesizer : public MidiSynthesizer
{
  private:
    /// The samples of the chip around a moment that its interpolation takes
    enum { POINTS = 4 };

    OplChip chip;
    BOOLEAN opl3;
    /// OWN: each voice deleted in the destructor.
    FmPlayedVoice *voices[OplChip::CHANNELS];
    FmNotes notes;
    /// The last samples of the chip, the oldest one first
    double leftSide[POINTS];
    double rightSide[POINTS];
    /// The samples of the chip in each one of the device, and the part of one since the second of the last ones
    double step;
    double part;

    void advanceChip();

    /**
    The curve of Catmull and Rom between the two points in the middle
    */
    /// BORROW: `pointsRef`: valid during the call; never deleted here.
    static double interpolate(const double *pointsRef, double t);

    static short toSample(double value);

    OplSynthesizer(const OplSynthesizer &other);
    OplSynthesizer &operator=(const OplSynthesizer &other);

  public:
    /**
    @param inOpl3 whether the chip is an OPL3 and not an OPL2
    */
    explicit OplSynthesizer(const FmInstrumentBank &bank, BOOLEAN inOpl3 = TRUE);

    virtual ~OplSynthesizer();

    virtual void reset(long sampleRate);

    virtual void processEvent(const MidiEvent &event);

    virtual void setChannelAudible(int channel, BOOLEAN audible);

    /// BORROW: `samplesRef`: valid during the call; never deleted here.
    virtual void render(short *samplesRef, long firstFrame, long frames);
};

#endif
