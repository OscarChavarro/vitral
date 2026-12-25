#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

/// The gain of a voice: several of them are heard at once
static const double VOICE_GAIN = 0.2;
static const double TREMOLO_FREQUENCY = 3.7;
static const double VIBRATO_FREQUENCY = 6.1;
/// The frequency of the key 0
static const double FIRST_FREQUENCY = 8.1758;
static const int KEYS_OF_OCTAVE = 12;
/// The keys that the chips play: the other ones go up or down by octaves to them
static const int FIRST_KEY = 12;
static const int LAST_KEY = 107;

FmSynthesizer::FmSynthesizer(const FmInstrumentBank &inBank)
    : notes(inBank, playedVoicesRef, VOICES), sampleRate(44100.0), time(0.0)
{
    long i;
    for (i = 0; i < VOICES; i++)
    {
        playedVoicesRef[i] = &voices[i];
    }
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
    for (i = 0; i < VOICES; i++)
    {
        voices[i].setSampleRate(inSampleRate);
    }
    notes.reset();
}

void FmSynthesizer::setChannelAudible(int channel, BOOLEAN inAudible)
{
    notes.setChannelAudible(channel, inAudible);
}

void FmSynthesizer::processEvent(const MidiEvent &event)
{
    notes.processEvent(event);
}

void FmSynthesizer::render(short *samplesRef, long firstFrame, long frames)
{
    long done;
    for (done = 0; done < frames; done += BLOCK)
    {
        renderBlock(samplesRef, firstFrame + done, Math::min((long)BLOCK, frames - done));
    }
}

void FmSynthesizer::renderBlock(short *samplesRef, long firstFrame, long frames)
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
            // The same power at any place between both sides
            const double angle = 0.5 * Math::PI * voice.getPan() / GeneralMidi::LAST_VALUE;
            const double gain = voice.isAudible() ? VOICE_GAIN : 0.0;
            voice.addTo(leftSide, rightSide, (int)frames, gain * Math::cos(angle), gain * Math::sin(angle), tremolo,
                        vibrato);
        }
    }
    for (i = 0; i < frames; i++)
    {
        samplesRef[2 * (firstFrame + i)] = toSample(leftSide[i]);
        samplesRef[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
    }
    time += frames / sampleRate;
}

short FmSynthesizer::toSample(double value)
{
    return (short)(Math::round(32767.0 * Math::max(-1.0, Math::min(1.0, value))));
}
