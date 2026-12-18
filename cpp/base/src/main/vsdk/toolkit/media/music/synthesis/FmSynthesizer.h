#ifndef __VSDK_FM_SYNTHESIZER__
#define __VSDK_FM_SYNTHESIZER__

#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerVoice.h"

class FmInstrument;
class FmVoice;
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
    static constexpr int VOICES = 48;
    /// The samples with the same envelopes
    static constexpr int BLOCK = 32;

  private:
    FmInstrumentBank bank;
    FmSynthesizerVoice voices[VOICES];
    int programs[GeneralMidi::CHANNELS];
    int volumes[GeneralMidi::CHANNELS];
    int expressions[GeneralMidi::CHANNELS];
    int pans[GeneralMidi::CHANNELS];
    /// The bend of each channel, in semitones
    double bends[GeneralMidi::CHANNELS];
    bool audible[GeneralMidi::CHANNELS];
    double leftSide[BLOCK];
    double rightSide[BLOCK];
    double sampleRate;
    double time;
    int notesStarted;

    void changeController(int channel, MidiEventController controller, int value);

    void changeLosses(int channel);

    /**
    The decibels that a velocity, and the volume and the expression of a channel,
    take from a note
    */
    double lossOf(int channel, int velocity) const;

    void startNote(int channel, int key, int velocity);

    void startVoice(const FmInstrument &instrument, const FmVoice &data, int channel, int key, int velocity,
                    double detune);

    /**
    A voice without a note, or else the one of the oldest released note, or of
    the oldest one
    */
    FmSynthesizerVoice &findVoice();

    void releaseNotes(int channel, int key);

    void renderBlock(short *samples, int firstFrame, int frames);

    static short toSample(double value);

  public:
    explicit FmSynthesizer(const FmInstrumentBank &inBank);

    /**
    The frequency of a pitch, in semitones from the key 0
    */
    static double frequencyOf(double pitch);

    void reset(int inSampleRate) override;

    void setChannelAudible(int channel, bool inAudible) override;

    void processEvent(const MidiEvent &event) override;

    void render(short *samples, int firstFrame, int frames) override;
};

#endif
