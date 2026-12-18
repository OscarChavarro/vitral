#include "vsdk/toolkit/common/VSDK.h"
#include <math.h>

#include "vsdk/toolkit/media/music/MidiAccompaniment.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"

MidiAccompaniment::MidiAccompaniment(MidiPlayer *inPlayer) : player(inPlayer), going(FALSE)
{
}

MidiAccompaniment::~MidiAccompaniment()
{
    player->stop();
    delete player;
}

void MidiAccompaniment::follow(double seconds)
{
    if (player->getDuration() <= 0.0)
    {
        return;
    }
    if (!going)
    {
        going = TRUE;
        player->seek(fmod(seconds, player->getDuration()));
        player->play();
    }
    else if (player->getState() == MidiPlayerState::PLAYING && player->getPosition() >= player->getDuration())
    {
        player->seek(0.0);
    }
}

void MidiAccompaniment::pause()
{
    going = FALSE;
    player->pause();
}

void MidiAccompaniment::dispose()
{
    going = FALSE;
    player->dispose();
}
