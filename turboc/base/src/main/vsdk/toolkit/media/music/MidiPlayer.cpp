#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEngine.h"
#include "vsdk/toolkit/media/music/MidiOutput.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"

const double MidiPlayer::TAIL = 1.0;

MidiPlayer::MidiPlayer(const MidiSequence &inSequence, MidiOutput &output)
    : sequence(inSequence), state(MidiPlayerState::STOPPED)
{
    long i;
    const MidiTempoMap map(inSequence);
    duration = map.getSeconds(inSequence.getLastTick());
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        volumes[i] = OF_THE_SEQUENCE;
        pans[i] = OF_THE_SEQUENCE;
        audible[i] = TRUE;
    }
    engine = output.createEngine(inSequence);
    start = 0.0;
}

MidiPlayer::~MidiPlayer()
{
    engine->stop();
    delete engine;
}

void MidiPlayer::setOutput(MidiOutput &output)
{
    long i;
    const BOOLEAN playing = state == MidiPlayerState::PLAYING;
    pause();
    delete engine;
    engine = output.createEngine(sequence);
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        engine->setVolume(i, volumes[i]);
        engine->setPan(i, pans[i]);
        engine->setAudible(i, audible[i]);
    }
    if (playing)
    {
        play();
    }
}

double MidiPlayer::getPosition() const
{
    return state == MidiPlayerState::PLAYING ? Math::min(duration, engine->getPosition()) : start;
}

BOOLEAN MidiPlayer::play()
{
    if (state == MidiPlayerState::PLAYING)
    {
        return TRUE;
    }
    if (start >= duration)
    {
        start = 0.0;
    }
    if (!engine->play(start))
    {
        return FALSE;
    }
    state = MidiPlayerState::PLAYING;
    return TRUE;
}

void MidiPlayer::pause()
{
    if (state == MidiPlayerState::PLAYING)
    {
        start = getPosition();
        engine->stop();
        state = MidiPlayerState::PAUSED;
    }
}

void MidiPlayer::stop()
{
    engine->stop();
    start = 0.0;
    state = MidiPlayerState::STOPPED;
}

void MidiPlayer::seek(double seconds)
{
    start = Math::max(0.0, Math::min(duration, seconds));
    if (state == MidiPlayerState::PLAYING)
    {
        engine->play(start);
    }
    else if (start > 0.0)
    {
        state = MidiPlayerState::PAUSED;
    }
}

void MidiPlayer::update()
{
    if (state == MidiPlayerState::PLAYING && (!engine->isPlaying() || engine->getPosition() >= duration + TAIL))
    {
        stop();
    }
}

void MidiPlayer::dispose()
{
    stop();
}

int MidiPlayer::getVolume(int channel) const
{
    return volumes[channel];
}

void MidiPlayer::setVolume(int channel, int volume)
{
    volumes[channel] = volume;
    engine->setVolume(channel, volume);
}

int MidiPlayer::getPan(int channel) const
{
    return pans[channel];
}

void MidiPlayer::setPan(int channel, int pan)
{
    pans[channel] = pan;
    engine->setPan(channel, pan);
}

void MidiPlayer::setAudible(int channel, BOOLEAN inAudible)
{
    audible[channel] = inAudible;
    engine->setAudible(channel, inAudible);
}

BOOLEAN MidiPlayer::isAudible(int channel) const
{
    return audible[channel];
}
