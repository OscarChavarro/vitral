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
    : bar(inBar), playerRef(NULL), pressed(FALSE), resumeAfterScrub(FALSE)
{
}

void MediaPlayerBarController::showPlayer(PcmSoundPlayer* inPlayerRef, const String& title)
{
    if ( playerRef != NULL && playerRef != inPlayerRef ) {
        playerRef->dispose();
    }
    playerRef = inPlayerRef;
    pressed = FALSE;
    resumeAfterScrub = FALSE;
    bar.setTitle(title);
    bar.setDuration(playerRef == NULL ? 0.0 : playerRef->getDuration());
    update();
}

void MediaPlayerBarController::update()
{
    if ( playerRef == NULL ) {
        bar.setPosition(0.0);
        bar.setState(PcmSoundPlayer::STOPPED);
        return;
    }
    if ( !bar.isScrubbing() ) {
        bar.setPosition(playerRef->getPosition());
    }
    bar.setState(playerRef->getState());
}

BOOLEAN MediaPlayerBarController::isAnimated() const
{
    return playerRef != NULL &&
        (playerRef->getState() == PcmSoundPlayer::PLAYING || bar.getState() != playerRef->getState());
}

BOOLEAN MediaPlayerBarController::processMousePressedEvent(const MouseEvent& e)
{
    if ( playerRef == NULL || e.getButton() != MouseEvent::BUTTON1 ||
         bar.press(e.getX(), e.getY()) == MediaPlayerBar::NONE ) {
        return FALSE;
    }
    pressed = TRUE;
    if ( bar.isScrubbing() ) {
        resumeAfterScrub = playerRef->getState() == PcmSoundPlayer::PLAYING;
        playerRef->pause();
        playerRef->seek(bar.getPosition());
    }
    return TRUE;
}

BOOLEAN MediaPlayerBarController::processMouseDraggedEvent(const MouseEvent& e)
{
    if ( !pressed ) {
        return FALSE;
    }
    if ( bar.drag(e.getX(), e.getY()) ) {
        playerRef->seek(bar.getPosition());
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
            if ( playerRef->getState() == PcmSoundPlayer::PLAYING ) {
                playerRef->pause();
            }
            else {
                playerRef->play();
            }
            break;
        case MediaPlayerBar::STOP:
            playerRef->stop();
            break;
        case MediaPlayerBar::TRACK:
        case MediaPlayerBar::KNOB:
            playerRef->seek(bar.getPosition());
            if ( resumeAfterScrub ) {
                playerRef->play();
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
    if ( playerRef == NULL ) {
        return FALSE;
    }
    bar.hover(e.getX(), e.getY());
    return bar.getHoveredPart() != MediaPlayerBar::NONE;
}
