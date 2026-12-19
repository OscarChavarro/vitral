#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

/// The gain of a voice: several of them are heard at once
static const double VOICE_GAIN = 0.2;
static const double TREMOLO_FREQUENCY = 3.7;
static const double VIBRATO_FREQUENCY = 6.1;
/// The decibels lost when a volume or a velocity is ten times lower
static const double DECIBELS_PER_DECADE = 40.0;
/// The frequency of the key 0
static const double FIRST_FREQUENCY = 8.1758;
static const int KEYS_OF_OCTAVE = 12;
/// The keys that the chips play: the other ones go up or down by octaves to them
static const int FIRST_KEY = 12;
static const int LAST_KEY = 107;

FmSynthesizer::FmSynthesizer(const FmInstrumentBank &inBank) : bank(inBank)
{
    long i;
    for (i = 0; i < VOICES; i++)
    {
        voices[i] = FmSynthesizerVoice();
    }
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        audible[i] = TRUE;
    }
    sampleRate = 44100.0;
    time = 0.0;
    notesStarted = 0;
    reset(44100L);
}

double FmSynthesizer::frequencyOf(double pitch)
{
    return FIRST_FREQUENCY * Math::pow(2.0, pitch / KEYS_OF_OCTAVE);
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

void FmSynthesizer::reset(long inSampleRate)
{
    long i;
    sampleRate = inSampleRate;
    time = 0.0;
    notesStarted = 0;
    for (i = 0; i < VOICES; i++)
    {
        voices[i].silence();
    }
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        programs[i] = 0;
        volumes[i] = GeneralMidi::DEFAULT_VOLUME;
        expressions[i] = GeneralMidi::FULL_EXPRESSION;
        pans[i] = GeneralMidi::CENTERED_PAN;
        bends[i] = 0.0;
    }
}

void FmSynthesizer::setChannelAudible(int channel, BOOLEAN inAudible)
{
    audible[channel] = inAudible;
}

void FmSynthesizer::processEvent(const MidiEvent &event)
{
    long i;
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
        bends[channel] = (double)(event.getBend() - GeneralMidi::CENTERED_BEND) * GeneralMidi::BEND_RANGE /
                         GeneralMidi::CENTERED_BEND;
        for (i = 0; i < VOICES; i++)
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
    int key;
    long i;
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
        for (key = 0; key < GeneralMidi::KEYS; key++)
        {
            releaseNotes(channel, key);
        }
        break;
    case MidiEventController::ALL_SOUNDS_OFF:
        for (i = 0; i < VOICES; i++)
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
    long i;
    for (i = 0; i < VOICES; i++)
    {
        if (voices[i].isActive() && voices[i].getChannel() == channel)
        {
            voices[i].setLoss(lossOf(channel, voices[i].getVelocity()));
        }
    }
}

double FmSynthesizer::lossOf(int channel, int velocity) const
{
    const double part = (double)velocity * volumes[channel] * expressions[channel] /
                        ((double)GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE);
    if (part <= 0.0)
    {
        return FmSynthesizerOperator::SILENCE;
    }
    return Math::min(FmSynthesizerOperator::SILENCE, -DECIBELS_PER_DECADE * Math::log10(part));
}

void FmSynthesizer::startNote(int channel, int key, int velocity)
{
    const BOOLEAN percussion = channel == GeneralMidi::PERCUSSION_CHANNEL;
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
    long i;
    FmSynthesizerVoice *found = &voices[0];
    for (i = 0; i < VOICES; i++)
    {
        FmSynthesizerVoice &voice = voices[i];
        if (!voice.isActive())
        {
            return voice;
        }
        BOOLEAN better = voice.isReleased();
        if (voice.isReleased() == found->isReleased())
        {
            better = voice.getOrder() < found->getOrder();
        }
        if (better)
        {
            found = &voice;
        }
    }
    return *found;
}

void FmSynthesizer::releaseNotes(int channel, int key)
{
    long i;
    for (i = 0; i < VOICES; i++)
    {
        FmSynthesizerVoice &voice = voices[i];
        if (voice.isActive() && !voice.isReleased() && voice.getChannel() == channel && voice.getKey() == key)
        {
            voice.release();
        }
    }
}

void FmSynthesizer::render(short *samples, long firstFrame, long frames)
{
    long done;
    for (done = 0; done < frames; done += BLOCK)
    {
        renderBlock(samples, firstFrame + done, Math::min((long)BLOCK, frames - done));
    }
}

void FmSynthesizer::renderBlock(short *samples, long firstFrame, long frames)
{
    long i;
    for (i = 0; i < frames; i++)
    {
        leftSide[i] = 0.0;
        rightSide[i] = 0.0;
    }
    const double tremolo = 0.5 - 0.5 * Math::cos(2.0 * Math::PI * TREMOLO_FREQUENCY * time);
    const double vibrato = Math::sin(2.0 * Math::PI * VIBRATO_FREQUENCY * time);
    for (i = 0; i < VOICES; i++)
    {
        FmSynthesizerVoice &voice = voices[i];
        if (voice.isActive())
        {
            const int channel = voice.getChannel();
            // The same power at any place between both sides
            const double angle = 0.5 * Math::PI * pans[channel] / GeneralMidi::LAST_VALUE;
            const double gain = audible[channel] ? VOICE_GAIN : 0.0;
            voice.addTo(leftSide, rightSide, (int)frames, gain * Math::cos(angle), gain * Math::sin(angle), tremolo,
                        vibrato);
        }
    }
    for (i = 0; i < frames; i++)
    {
        samples[2 * (firstFrame + i)] = toSample(leftSide[i]);
        samples[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
    }
    time += frames / sampleRate;
}

short FmSynthesizer::toSample(double value)
{
    return (short)(Math::round(32767.0 * Math::max(-1.0, Math::min(1.0, value))));
}
