#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmNotes.h"
#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

namespace
{

/// The decibels lost when a volume or a velocity is ten times lower
constexpr double DECIBELS_PER_DECADE = 40.0;

} // namespace

FmNotes::FmNotes(const FmInstrumentBank &inBank, FmPlayedVoice *const *inVoices, int inVoiceCount)
    : bank(inBank), voices(inVoices), voiceCount(inVoiceCount), programs(), volumes(), expressions(), pans(), bends(),
      notesStarted(0)
{
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        audible[i] = true;
    }
}

void FmNotes::reset()
{
    notesStarted = 0;
    for (int i = 0; i < voiceCount; i++)
    {
        voices[i]->release();
        voices[i]->silence();
    }
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        programs[i] = 0;
        volumes[i] = GeneralMidi::DEFAULT_VOLUME;
        expressions[i] = GeneralMidi::FULL_EXPRESSION;
        pans[i] = GeneralMidi::CENTERED_PAN;
        bends[i] = 0.0;
    }
}

void FmNotes::setChannelAudible(int channel, bool inAudible)
{
    audible[channel] = inAudible;
    changePlaces(channel);
}

void FmNotes::processEvent(const MidiEvent &event)
{
    const int channel = event.getChannel();
    if (event.isKeyPress())
    {
        startNote(channel, event.getData(0), event.getData(1));
        return;
    }
    if (event.isKeyRelease())
    {
        releaseNotes(channel, event.getData(0));
        return;
    }
    switch (event.getCommand())
    {
    case MidiEventCommand::PROGRAM_CHANGE:
        programs[channel] = event.getData(0);
        break;
    case MidiEventCommand::CONTROL_CHANGE:
        changeController(channel, event.getController(), event.getData(1));
        break;
    case MidiEventCommand::PITCH_BEND:
        bends[channel] = static_cast<double>(event.getBend() - GeneralMidi::CENTERED_BEND) * GeneralMidi::BEND_RANGE /
                         GeneralMidi::CENTERED_BEND;
        for (int i = 0; i < voiceCount; i++)
        {
            if (voices[i]->isActive() && voices[i]->getChannel() == channel)
            {
                voices[i]->setBend(bends[channel]);
            }
        }
        break;
    default:
        break;
    }
}

void FmNotes::changeController(int channel, MidiEventController controller, int value)
{
    switch (controller)
    {
    case MidiEventController::VOLUME:
        volumes[channel] = value;
        changeLosses(channel);
        break;
    case MidiEventController::EXPRESSION:
        expressions[channel] = value;
        changeLosses(channel);
        break;
    case MidiEventController::PAN:
        pans[channel] = value;
        changePlaces(channel);
        break;
    case MidiEventController::ALL_NOTES_OFF:
        for (int key = 0; key < GeneralMidi::KEYS; key++)
        {
            releaseNotes(channel, key);
        }
        break;
    case MidiEventController::ALL_SOUNDS_OFF:
        for (int i = 0; i < voiceCount; i++)
        {
            if (voices[i]->getChannel() == channel)
            {
                voices[i]->release();
                voices[i]->silence();
            }
        }
        break;
    default:
        break;
    }
}

void FmNotes::changePlaces(int channel)
{
    for (int i = 0; i < voiceCount; i++)
    {
        if (voices[i]->isActive() && voices[i]->getChannel() == channel)
        {
            voices[i]->setPlace(pans[channel], audible[channel]);
        }
    }
}

void FmNotes::changeLosses(int channel)
{
    for (int i = 0; i < voiceCount; i++)
    {
        if (voices[i]->isActive() && voices[i]->getChannel() == channel)
        {
            voices[i]->setLoss(lossOf(channel, voices[i]->getVelocity()));
        }
    }
}

double FmNotes::lossOf(int channel, int velocity) const
{
    const double part = static_cast<double>(velocity) * volumes[channel] * expressions[channel] /
                        (GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE);
    return part <= 0.0
               ? FmSynthesizerOperator::SILENCE
               : java::Math::min(FmSynthesizerOperator::SILENCE, -DECIBELS_PER_DECADE * java::Math::log10(part));
}

void FmNotes::startNote(int channel, int key, int velocity)
{
    const bool percussion = channel == GeneralMidi::PERCUSSION_CHANNEL;
    if (percussion && !bank.hasPercussion(key))
    {
        return;
    }
    releaseNotes(channel, key);
    const FmInstrument &instrument = percussion ? bank.getPercussion(key) : bank.getProgram(programs[channel]);
    startVoice(instrument, 0, channel, key, velocity);
    if (instrument.isDoubleVoice())
    {
        startVoice(instrument, 1, channel, key, velocity);
    }
    notesStarted++;
}

void FmNotes::startVoice(const FmInstrument &instrument, int index, int channel, int key, int velocity)
{
    FmPlayedVoice &voice = findVoice();
    if (index > 0 && voice.isActive() && !voice.isReleased() && !voice.isSecond())
    {
        // The note is heard without its second voice rather than another one lost
        return;
    }
    voice.take(channel, key, velocity, notesStarted, index > 0);
    voice.start(instrument.getVoice(index), FmSynthesizer::pitchOf(instrument, index, key), bends[channel]);
    voice.setLoss(lossOf(channel, velocity));
    voice.setPlace(pans[channel], audible[channel]);
}

FmPlayedVoice &FmNotes::findVoice() const
{
    FmPlayedVoice *found = voices[0];
    for (int i = 1; i < voiceCount; i++)
    {
        const int better = worthOf(*voices[i]) - worthOf(*found);
        if (better < 0 || (better == 0 && voices[i]->getOrder() < found->getOrder()))
        {
            found = voices[i];
        }
    }
    return *found;
}

int FmNotes::worthOf(const FmPlayedVoice &voice)
{
    if (!voice.isActive())
    {
        return 0;
    }
    if (voice.isReleased())
    {
        return 1;
    }
    return voice.isSecond() ? 2 : 3;
}

void FmNotes::releaseNotes(int channel, int key)
{
    for (int i = 0; i < voiceCount; i++)
    {
        FmPlayedVoice &voice = *voices[i];
        if (voice.isActive() && !voice.isReleased() && voice.getChannel() == channel && voice.getKey() == key)
        {
            voice.release();
        }
    }
}
