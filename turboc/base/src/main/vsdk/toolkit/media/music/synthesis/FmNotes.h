#ifndef __VSDK_FM_NOTES__
#define __VSDK_FM_NOTES__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"

class FmInstrument;
class FmPlayedVoice;
class MidiEvent;

/**
Plays the messages of the 16 channels of MIDI with the voices of a synthesizer of FM and the instruments of an
`FmInstrumentBank`: one or two voices for each note, and the percussion of the channel 10. It keeps the program, the
controllers and the bend of each channel, and chooses which voice plays each note.

How a voice sounds is of each synthesizer.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmNotes`.
C++ port note: it keeps a copy of the bank, and the voices are not owned: they
may be given after it is made, before its first `reset`.
*/
class FmNotes
{
  private:
    FmInstrumentBank bank;
    FmPlayedVoice *const *voices;
    int voiceCount;
    int programs[GeneralMidi::CHANNELS];
    int volumes[GeneralMidi::CHANNELS];
    int expressions[GeneralMidi::CHANNELS];
    int pans[GeneralMidi::CHANNELS];
    /// The bend of each channel, in semitones
    double bends[GeneralMidi::CHANNELS];
    BOOLEAN audible[GeneralMidi::CHANNELS];
    long notesStarted;

    void changeController(int channel, MidiEventController controller, int value);

    void changePlaces(int channel);

    void changeLosses(int channel);

    /**
    The decibels that a velocity, and the volume and the expression of a channel,
    take from a note
    */
    double lossOf(int channel, int velocity) const;

    void startNote(int channel, int key, int velocity);

    void startVoice(const FmInstrument &instrument, int index, int channel, int key, int velocity);

    /**
    The voice that is missed the least: one without a note, or else the oldest one of the released notes, of the second
    voices of the instruments, or of all of them
    */
    FmPlayedVoice &findVoice() const;

    static int worthOf(const FmPlayedVoice &voice);

    void releaseNotes(int channel, int key);

  public:
    /**
    @param inVoices the ones of the synthesizer, which keeps them too
    */
    FmNotes(const FmInstrumentBank &inBank, FmPlayedVoice *const *inVoices, int inVoiceCount);

    /**
    Silence, with the values of General MIDI; the channels that are not audible stay so
    */
    void reset();

    void setChannelAudible(int channel, BOOLEAN inAudible);

    void processEvent(const MidiEvent &event);
};

#endif
