#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBarController.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"

MediaPlayerBarController::MediaPlayerBarController(MediaPlayerBar& inBar)
    : bar(inBar), playerRef(nullptr), pressed(false), resumeAfterScrub(false)
{
}

void MediaPlayerBarController::showPlayer(PcmSoundPlayer* inPlayerRef, const java::String& title)
{
    if ( playerRef != nullptr && playerRef != inPlayerRef ) {
        playerRef->dispose();
    }
    playerRef = inPlayerRef;
    pressed = false;
    resumeAfterScrub = false;
    bar.setTitle(title);
    bar.setDuration(playerRef == nullptr ? 0.0 : playerRef->getDuration());
    update();
}

void MediaPlayerBarController::update()
{
    if ( playerRef == nullptr ) {
        bar.setPosition(0.0);
        bar.setState(PcmSoundPlayer::STOPPED);
        return;
    }
    if ( !bar.isScrubbing() ) {
        bar.setPosition(playerRef->getPosition());
    }
    bar.setState(playerRef->getState());
}

bool MediaPlayerBarController::isAnimated() const
{
    return playerRef != nullptr &&
        (playerRef->getState() == PcmSoundPlayer::PLAYING || bar.getState() != playerRef->getState());
}

bool MediaPlayerBarController::processMousePressedEvent(const MouseEvent& e)
{
    if ( playerRef == nullptr || e.getButton() != MouseEvent::BUTTON1 ||
         bar.press(e.getX(), e.getY()) == MediaPlayerBar::NONE ) {
        return false;
    }
    pressed = true;
    if ( bar.isScrubbing() ) {
        resumeAfterScrub = playerRef->getState() == PcmSoundPlayer::PLAYING;
        playerRef->pause();
        playerRef->seek(bar.getPosition());
    }
    return true;
}

bool MediaPlayerBarController::processMouseDraggedEvent(const MouseEvent& e)
{
    if ( !pressed ) {
        return false;
    }
    if ( bar.drag(e.getX(), e.getY()) ) {
        playerRef->seek(bar.getPosition());
    }
    return true;
}

bool MediaPlayerBarController::processMouseReleasedEvent(const MouseEvent& e)
{
    if ( !pressed ) {
        return false;
    }
    pressed = false;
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
    resumeAfterScrub = false;
    update();
    return true;
}

bool MediaPlayerBarController::processMouseMovedEvent(const MouseEvent& e)
{
    if ( playerRef == nullptr ) {
        return false;
    }
    bar.hover(e.getX(), e.getY());
    return bar.getHoveredPart() != MediaPlayerBar::NONE;
}
