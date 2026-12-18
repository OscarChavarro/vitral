#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundOutput.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"

PcmSoundPlayer::PcmSoundPlayer(const PcmSound &inSound, PcmSoundOutput &inOutput)
    : sound(inSound), output(inOutput), state(STOPPED), restPosition(0.0)
{
}

double PcmSoundPlayer::getDuration() const
{
    return sound.getDuration();
}

int PcmSoundPlayer::getState()
{
    if (state == PLAYING && !output.isPlaying())
    {
        stop();
    }
    return state;
}

double PcmSoundPlayer::getPosition()
{
    return getState() == PLAYING ? inside(output.getPosition()) : restPosition;
}

double PcmSoundPlayer::inside(double seconds) const
{
    return Math::max(0.0, Math::min(getDuration(), seconds));
}

BOOLEAN PcmSoundPlayer::play()
{
    if (getState() == PLAYING)
    {
        return TRUE;
    }
    if (getDuration() <= 0.0)
    {
        return FALSE;
    }
    const double from = restPosition < getDuration() ? restPosition : 0.0;
    if (!output.start(from))
    {
        return FALSE;
    }
    restPosition = from;
    state = PLAYING;
    return TRUE;
}

void PcmSoundPlayer::pause()
{
    if (getState() != PLAYING)
    {
        return;
    }
    restPosition = getPosition();
    output.stop();
    state = PAUSED;
}

void PcmSoundPlayer::stop()
{
    output.stop();
    restPosition = 0.0;
    state = STOPPED;
}

void PcmSoundPlayer::seek(double seconds)
{
    const int before = getState();
    restPosition = inside(seconds);
    if (before == PLAYING)
    {
        output.stop();
        state = output.start(restPosition) ? PLAYING : PAUSED;
    }
    else if (before == STOPPED && restPosition > 0.0)
    {
        state = PAUSED;
    }
}

void PcmSoundPlayer::dispose()
{
    stop();
    output.dispose();
}
