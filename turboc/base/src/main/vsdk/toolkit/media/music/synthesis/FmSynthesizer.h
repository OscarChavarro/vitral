#ifndef __VSDK_FM_SYNTHESIZER__
#define __VSDK_FM_SYNTHESIZER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerVoice.h"

class FmInstrument;
class MidiEvent;

/**
Plays MIDI by FM synthesis, the one of the cards of the games of the nineties
(Adlib, Sound Blaster...), with the instruments of an `FmInstrumentBank`: one or
two voices for each note, each one of a modulator and a carrier, and the
percussion of the channel 10.

It computes the waves of the operators with floating point numbers, with the
times and the depths of the chips of the OPL family. It is not an emulator of a
chip: it does not give its samples one by one, has more voices than it, and
places each channel anywhere between both sides.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmSynthesizer`.
C++ port note: it keeps a copy of the bank.
*/
class FmSynthesizer : public MidiSynthesizer
{
  public:
    /// The notes at once, or half of them for the instruments of two voices
    enum { VOICES = 48 };
    /// The samples with the same envelopes
    enum { BLOCK = 32 };

  private:
    FmInstrumentBank bank;
    FmSynthesizerVoice voices[VOICES];
    int programs[GeneralMidi::CHANNELS];
    int volumes[GeneralMidi::CHANNELS];
    int expressions[GeneralMidi::CHANNELS];
    int pans[GeneralMidi::CHANNELS];
    /// The bend of each channel, in semitones
    double bends[GeneralMidi::CHANNELS];
    BOOLEAN audible[GeneralMidi::CHANNELS];
    double leftSide[BLOCK];
    double rightSide[BLOCK];
    double sampleRate;
    double time;
    long notesStarted;

    void changeController(int channel, MidiEventController controller, int value);

    void changeLosses(int channel);

    /**
    The decibels that a velocity, and the volume and the expression of a channel,
    take from a note
    */
    double lossOf(int channel, int velocity) const;

    void startNote(int channel, int key, int velocity);

    void startVoice(const FmInstrument &instrument, int index, int channel, int key, int velocity);

    /**
    A voice without a note, or else the one of the oldest released note, or of
    the oldest one
    */
    FmSynthesizerVoice &findVoice();

    void releaseNotes(int channel, int key);

    void renderBlock(short *samples, long firstFrame, long frames);

    static short toSample(double value);

  public:
    explicit FmSynthesizer(const FmInstrumentBank &inBank);

    /**
    The frequency of a pitch, in semitones from the key 0
    */
    static double frequencyOf(double pitch);

    /**
    The pitch, in semitones from the key 0, that a voice of an instrument gives
    to a key: the fixed key of the instrument or the one of the note, with the
    offset of the voice, in the octaves that the chips play, and with the detune
    of the second voice
    @param voice 0 for the first voice and 1 for the second one
    */
    static double pitchOf(const FmInstrument &instrument, int voice, int key);

    virtual void reset(long inSampleRate);

    virtual void setChannelAudible(int channel, BOOLEAN inAudible);

    virtual void processEvent(const MidiEvent &event);

    virtual void render(short *samples, long firstFrame, long frames);
};

#endif
