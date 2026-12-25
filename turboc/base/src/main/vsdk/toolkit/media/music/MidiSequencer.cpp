#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiSequencer.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"

const long MidiSequencer::SAMPLE_RATE = 44100L;

MidiSequencer::MidiSequencer(const MidiSequence &sequence, MidiSynthesizer &inSynthesizer, SoundDevice &inDevice)
    : synthesizer(inSynthesizer), device(inDevice), events(sequence.getEventsInOrder())
{
    long i;
    const MidiTempoMap map(sequence);
    for (i = 0; i < events.size(); i++)
    {
        times.add(map.getSeconds(events.get(i).getTick()));
    }
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        volumes[i] = MidiPlayer::OF_THE_SEQUENCE;
        pans[i] = MidiPlayer::OF_THE_SEQUENCE;
        audible[i] = TRUE;
    }
    playing = FALSE;
    looping = FALSE;
    nextEvent = 0;
    start = 0.0;
    framesGiven = 0;
    lastFillTime = 0;
}

ReentrantLock &MidiSequencer::getMutex() const
{
    return ((MidiSequencer *)this)->mutex;
}

BOOLEAN MidiSequencer::play(double second)
{
    goTo(second);
    if (isPlaying())
    {
        return TRUE;
    }
    playing = device.open(SAMPLE_RATE, STEREO, (int)(SAMPLE_RATE / PERIODS_PER_SECOND), this);
    return playing;
}

void MidiSequencer::stop()
{
    if (playing)
    {
        start = getPosition();
        playing = FALSE;
        device.close();
        synthesizer.reset(SAMPLE_RATE);
    }
}

BOOLEAN MidiSequencer::isPlaying() const
{
    return playing && device.isOpen();
}

double MidiSequencer::getPosition() const
{
    return playing ? getHeardPosition() : start;
}

double MidiSequencer::getHeardPosition() const
{
    const ReentrantLockGuard guard(getMutex());
    if (framesGiven == 0)
    {
        return start;
    }
    const double rate = Math::max(1L, device.getSampleRate());
    const double period = device.getFramesPerPeriod() / rate;
    const double since = (System::currentTimeMillis() - lastFillTime) * 1.0e-3;
    const double position =
        start + Math::max(0.0, framesGiven / rate - PERIODS_AHEAD * period + Math::min(period, since));
    // The end of the sequence is heard yet when the samples given are of its start
    return position < 0.0 ? position + times.get(times.size() - 1) : position;
}

void MidiSequencer::setLooping(BOOLEAN inLooping)
{
    const ReentrantLockGuard guard(getMutex());
    looping = inLooping;
}

void MidiSequencer::setVolume(int channel, int volume)
{
    const ReentrantLockGuard guard(getMutex());
    volumes[channel] = volume;
    changeMixerValue(channel, MidiEventController::VOLUME, volume, GeneralMidi::DEFAULT_VOLUME);
}

void MidiSequencer::setPan(int channel, int pan)
{
    const ReentrantLockGuard guard(getMutex());
    pans[channel] = pan;
    changeMixerValue(channel, MidiEventController::PAN, pan, GeneralMidi::CENTERED_PAN);
}

void MidiSequencer::changeMixerValue(int channel, MidiEventController controller, int value, int defaultValue)
{
    if (playing)
    {
        int given = value;
        if (value == MidiPlayer::OF_THE_SEQUENCE)
        {
            given = findValue(channel, controller, defaultValue);
        }
        synthesizer.processEvent(MidiEvent::ofController(0, channel, controller, given));
    }
}

void MidiSequencer::setAudible(int channel, BOOLEAN inAudible)
{
    const ReentrantLockGuard guard(getMutex());
    audible[channel] = inAudible;
    synthesizer.setChannelAudible(channel, inAudible);
}

int MidiSequencer::findValue(int channel, MidiEventController controller, int defaultValue) const
{
    long i;
    for (i = nextEvent - 1; i >= 0; i--)
    {
        const MidiEvent &event = events.get(i);
        if (event.getChannel() == channel && event.getController() == controller)
        {
            return event.getData(1);
        }
    }
    return defaultValue;
}

void MidiSequencer::goTo(double seconds)
{
    const ReentrantLockGuard guard(getMutex());
    start = seconds;
    framesGiven = 0;
    nextEvent = 0;
    prepare();
}

void MidiSequencer::prepare()
{
    int channel;
    synthesizer.reset(device.isOpen() ? device.getSampleRate() : SAMPLE_RATE);
    for (channel = 0; channel < GeneralMidi::CHANNELS; channel++)
    {
        synthesizer.setChannelAudible(channel, audible[channel]);
        giveMixerValue(channel, MidiEventController::VOLUME, volumes[channel]);
        giveMixerValue(channel, MidiEventController::PAN, pans[channel]);
    }
    while (nextEvent < times.size() && times.get(nextEvent) < start)
    {
        const MidiEvent &event = events.get(nextEvent);
        if (!event.isKeyPress() && !event.isKeyRelease())
        {
            give(event);
        }
        nextEvent++;
    }
}

void MidiSequencer::giveMixerValue(int channel, MidiEventController controller, int value)
{
    if (value != MidiPlayer::OF_THE_SEQUENCE)
    {
        synthesizer.processEvent(MidiEvent::ofController(0, channel, controller, value));
    }
}

void MidiSequencer::give(const MidiEvent &event)
{
    if (!event.isOfChannel())
    {
        return;
    }
    const int channel = event.getChannel();
    if ((event.getController() == MidiEventController::VOLUME && volumes[channel] != MidiPlayer::OF_THE_SEQUENCE) ||
        (event.getController() == MidiEventController::PAN && pans[channel] != MidiPlayer::OF_THE_SEQUENCE))
    {
        return;
    }
    synthesizer.processEvent(event);
}

void MidiSequencer::fill(short *samplesRef, int frames)
{
    const ReentrantLockGuard guard(getMutex());
    const long rate = device.getSampleRate();
    if (framesGiven == 0)
    {
        // The rate of the device is known only after it is open
        nextEvent = 0;
        prepare();
    }
    long given = 0;
    while (given < frames)
    {
        while (nextEvent < times.size() && frameOf(nextEvent, rate) <= framesGiven + given)
        {
            give(events.get(nextEvent));
            nextEvent++;
        }
        if (looping && nextEvent > 0 && nextEvent == times.size() && times.get(nextEvent - 1) > 0.0)
        {
            startAgain(framesGiven + given, rate);
            continue;
        }
        long count = frames - given;
        if (nextEvent < times.size())
        {
            count = (long)Math::min((double)count, frameOf(nextEvent, rate) - framesGiven - given);
        }
        synthesizer.render(samplesRef, given, count);
        given += count;
    }
    framesGiven += frames;
    lastFillTime = System::currentTimeMillis();
}

void MidiSequencer::startAgain(long frame, long rate)
{
    int channel;
    start = -(double)frame / rate;
    nextEvent = 0;
    for (channel = 0; channel < GeneralMidi::CHANNELS; channel++)
    {
        give(MidiEvent::ofController(0, channel, MidiEventController::ALL_NOTES_OFF, 0));
        give(MidiEvent::ofController(0, channel, MidiEventController::VOLUME, GeneralMidi::DEFAULT_VOLUME));
        give(MidiEvent::ofController(0, channel, MidiEventController::EXPRESSION, GeneralMidi::FULL_EXPRESSION));
        give(MidiEvent::ofController(0, channel, MidiEventController::PAN, GeneralMidi::CENTERED_PAN));
        give(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, channel, 0, 0));
        give(MidiEvent::ofChannel(0, MidiEventCommand::PITCH_BEND, channel, 0, GeneralMidi::CENTERED_BEND >> 7));
    }
}

double MidiSequencer::frameOf(long event, long rate) const
{
    return Math::ceil((times.get(event) - start) * rate);
}
