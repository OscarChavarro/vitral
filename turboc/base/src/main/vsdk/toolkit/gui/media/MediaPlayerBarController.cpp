#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBarController.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"

const Class MediaPlayerBarController::CLASS = { "MediaPlayerBarController", &Controller::CLASS };

const Class *
MediaPlayerBarController::getClass() const
{
    return &CLASS;
}

MediaPlayerBarController::MediaPlayerBarController(MediaPlayerBar& inBar)
    : bar(inBar), player(NULL), pressed(FALSE), resumeAfterScrub(FALSE)
{
}

void MediaPlayerBarController::showPlayer(PcmSoundPlayer* inPlayer, const String& title)
{
    if ( player != NULL && player != inPlayer ) {
        player->dispose();
    }
    player = inPlayer;
    pressed = FALSE;
    resumeAfterScrub = FALSE;
    bar.setTitle(title);
    bar.setDuration(player == NULL ? 0.0 : player->getDuration());
    update();
}

void MediaPlayerBarController::update()
{
    if ( player == NULL ) {
        bar.setPosition(0.0);
        bar.setState(PcmSoundPlayer::STOPPED);
        return;
    }
    if ( !bar.isScrubbing() ) {
        bar.setPosition(player->getPosition());
    }
    bar.setState(player->getState());
}

BOOLEAN MediaPlayerBarController::isAnimated() const
{
    return player != NULL &&
        (player->getState() == PcmSoundPlayer::PLAYING || bar.getState() != player->getState());
}

BOOLEAN MediaPlayerBarController::processMousePressedEvent(const MouseEvent& e)
{
    if ( player == NULL || e.getButton() != MouseEvent::BUTTON1 ||
         bar.press(e.getX(), e.getY()) == MediaPlayerBar::NONE ) {
        return FALSE;
    }
    pressed = TRUE;
    if ( bar.isScrubbing() ) {
        resumeAfterScrub = player->getState() == PcmSoundPlayer::PLAYING;
        player->pause();
        player->seek(bar.getPosition());
    }
    return TRUE;
}

BOOLEAN MediaPlayerBarController::processMouseDraggedEvent(const MouseEvent& e)
{
    if ( !pressed ) {
        return FALSE;
    }
    if ( bar.drag(e.getX(), e.getY()) ) {
        player->seek(bar.getPosition());
    }
    return TRUE;
}

BOOLEAN MediaPlayerBarController::processMouseReleasedEvent(const MouseEvent& e)
{
    if ( !pressed ) {
        return FALSE;
    }
    pressed = FALSE;
    switch ( bar.release(e.getX(), e.getY()) ) {
        case MediaPlayerBar::PLAY_PAUSE:
            if ( player->getState() == PcmSoundPlayer::PLAYING ) {
                player->pause();
            }
            else {
                player->play();
            }
            break;
        case MediaPlayerBar::STOP:
            player->stop();
            break;
        case MediaPlayerBar::TRACK:
        case MediaPlayerBar::KNOB:
            player->seek(bar.getPosition());
            if ( resumeAfterScrub ) {
                player->play();
            }
            break;
        default:
            break;
    }
    resumeAfterScrub = FALSE;
    update();
    return TRUE;
}

BOOLEAN MediaPlayerBarController::processMouseMovedEvent(const MouseEvent& e)
{
    if ( player == NULL ) {
        return FALSE;
    }
    bar.hover(e.getX(), e.getY());
    return bar.getHoveredPart() != MediaPlayerBar::NONE;
}
