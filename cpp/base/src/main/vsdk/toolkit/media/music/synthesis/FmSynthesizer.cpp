#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

namespace
{

/// The gain of a voice: several of them are heard at once
constexpr double VOICE_GAIN = 0.2;
constexpr double TREMOLO_FREQUENCY = 3.7;
constexpr double VIBRATO_FREQUENCY = 6.1;
/// The decibels lost when a volume or a velocity is ten times lower
constexpr double DECIBELS_PER_DECADE = 40.0;
/// The frequency of the key 0
constexpr double FIRST_FREQUENCY = 8.1758;
constexpr int KEYS_OF_OCTAVE = 12;
/// The keys that the chips play: the other ones go up or down by octaves to them
constexpr int FIRST_KEY = 12;
constexpr int LAST_KEY = 107;

} // namespace

constexpr int FmSynthesizer::VOICES;
constexpr int FmSynthesizer::BLOCK;

FmSynthesizer::FmSynthesizer(const FmInstrumentBank &inBank) : bank(inBank)
{
    for (int i = 0; i < VOICES; i++)
    {
        voices[i] = FmSynthesizerVoice();
    }
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        audible[i] = true;
    }
    sampleRate = 44100.0;
    time = 0.0;
    notesStarted = 0;
    reset(44100);
}

double FmSynthesizer::frequencyOf(double pitch)
{
    return FIRST_FREQUENCY * java::Math::pow(2.0, pitch / KEYS_OF_OCTAVE);
}

double FmSynthesizer::pitchOf(const FmInstrument &instrument, int voice, int key)
{
    int sounded = key;
    if (instrument.hasFixedKey())
    {
        sounded = instrument.getFixedKey();
    }
    sounded += instrument.getVoice(voice).getKeyOffset();
    while (sounded < FIRST_KEY)
    {
        sounded += KEYS_OF_OCTAVE;
    }
    while (sounded > LAST_KEY)
    {
        sounded -= KEYS_OF_OCTAVE;
    }
    return sounded + (voice == 0 ? 0.0 : instrument.getDetune());
}

void FmSynthesizer::reset(int inSampleRate)
{
    sampleRate = inSampleRate;
    time = 0.0;
    notesStarted = 0;
    for (int i = 0; i < VOICES; i++)
    {
        voices[i].silence();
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

void FmSynthesizer::setChannelAudible(int channel, bool inAudible)
{
    audible[channel] = inAudible;
}

void FmSynthesizer::processEvent(const MidiEvent &event)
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
        for (int i = 0; i < VOICES; i++)
        {
            if (voices[i].isActive() && voices[i].getChannel() == channel)
            {
                voices[i].setBend(bends[channel]);
            }
        }
        break;
    default:
        break;
    }
}

void FmSynthesizer::changeController(int channel, MidiEventController controller, int value)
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
        break;
    case MidiEventController::ALL_NOTES_OFF:
        for (int key = 0; key < GeneralMidi::KEYS; key++)
        {
            releaseNotes(channel, key);
        }
        break;
    case MidiEventController::ALL_SOUNDS_OFF:
        for (int i = 0; i < VOICES; i++)
        {
            if (voices[i].getChannel() == channel)
            {
                voices[i].silence();
            }
        }
        break;
    default:
        break;
    }
}

void FmSynthesizer::changeLosses(int channel)
{
    for (int i = 0; i < VOICES; i++)
    {
        if (voices[i].isActive() && voices[i].getChannel() == channel)
        {
            voices[i].setLoss(lossOf(channel, voices[i].getVelocity()));
        }
    }
}

double FmSynthesizer::lossOf(int channel, int velocity) const
{
    const double part = static_cast<double>(velocity) * volumes[channel] * expressions[channel] /
                        (GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE);
    return part <= 0.0
               ? FmSynthesizerOperator::SILENCE
               : java::Math::min(FmSynthesizerOperator::SILENCE, -DECIBELS_PER_DECADE * java::Math::log10(part));
}

void FmSynthesizer::startNote(int channel, int key, int velocity)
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

void FmSynthesizer::startVoice(const FmInstrument &instrument, int index, int channel, int key, int velocity)
{
    FmSynthesizerVoice &voice = findVoice();
    voice.start(instrument.getVoice(index), channel, key, velocity, pitchOf(instrument, index, key), bends[channel],
                sampleRate, notesStarted);
    voice.setLoss(lossOf(channel, velocity));
}

FmSynthesizerVoice &FmSynthesizer::findVoice()
{
    FmSynthesizerVoice *found = &voices[0];
    for (int i = 0; i < VOICES; i++)
    {
        FmSynthesizerVoice &voice = voices[i];
        if (!voice.isActive())
        {
            return voice;
        }
        if (voice.isReleased() == found->isReleased() ? voice.getOrder() < found->getOrder() : voice.isReleased())
        {
            found = &voice;
        }
    }
    return *found;
}

void FmSynthesizer::releaseNotes(int channel, int key)
{
    for (int i = 0; i < VOICES; i++)
    {
        FmSynthesizerVoice &voice = voices[i];
        if (voice.isActive() && !voice.isReleased() && voice.getChannel() == channel && voice.getKey() == key)
        {
            voice.release();
        }
    }
}

void FmSynthesizer::render(short *samples, int firstFrame, int frames)
{
    for (int done = 0; done < frames; done += BLOCK)
    {
        renderBlock(samples, firstFrame + done, java::Math::min(BLOCK, frames - done));
    }
}

void FmSynthesizer::renderBlock(short *samples, int firstFrame, int frames)
{
    for (int i = 0; i < frames; i++)
    {
        leftSide[i] = 0.0;
        rightSide[i] = 0.0;
    }
    const double tremolo = 0.5 - 0.5 * java::Math::cos(2.0 * java::Math::PI * TREMOLO_FREQUENCY * time);
    const double vibrato = java::Math::sin(2.0 * java::Math::PI * VIBRATO_FREQUENCY * time);
    for (int i = 0; i < VOICES; i++)
    {
        FmSynthesizerVoice &voice = voices[i];
        if (voice.isActive())
        {
            const int channel = voice.getChannel();
            // The same power at any place between both sides
            const double angle = 0.5 * java::Math::PI * pans[channel] / GeneralMidi::LAST_VALUE;
            const double gain = audible[channel] ? VOICE_GAIN : 0.0;
            voice.addTo(leftSide, rightSide, frames, gain * java::Math::cos(angle), gain * java::Math::sin(angle),
                        tremolo, vibrato);
        }
    }
    for (int i = 0; i < frames; i++)
    {
        samples[2 * (firstFrame + i)] = toSample(leftSide[i]);
        samples[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
    }
    time += frames / sampleRate;
}

short FmSynthesizer::toSample(double value)
{
    return static_cast<short>(java::Math::round(32767.0 * java::Math::max(-1.0, java::Math::min(1.0, value))));
}
