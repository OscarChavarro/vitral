#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollController.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollListener.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"

static const double ZOOM_STEP = 1.25;
static const double WHEEL_SCROLL = 60.0;
static const double KEY_STEP = 40.0;

const Class PianoRollController::CLASS = {"PianoRollController", &Controller::CLASS};
const double PianoRollController::CLICK_DISTANCE = 4.0;

const Class *PianoRollController::getClass() const
{
    return &CLASS;
}

PianoRollController::PianoRollController(PianoRoll &inRoll, MidiPlayer *inPlayerRef)
    : roll(inRoll), playerRef(inPlayerRef), outputs(), selectedOutput(-1), moreOutputs(TRUE), listenerRef(NULL),
      pressed(PianoRollPartKind::NONE, -1, -1), pressX(0.0), pressY(0.0), lastX(0.0), lastY(0.0), grip(0.0),
      moved(FALSE), resumeAfterSeek(FALSE), pointed(FALSE)
{
}

void PianoRollController::setListener(PianoRollListener *inListenerRef)
{
    listenerRef = inListenerRef;
}

void PianoRollController::setOutputs(const ArrayList<MidiOutput *> &inOutputs)
{
    outputs = inOutputs;
    const int found = findOutput(roll.getOutputName());
    if (found >= 0)
    {
        selectedOutput = found;
    }
    else if (!outputs.isEmpty())
    {
        selectOutput(0);
    }
}

int PianoRollController::findOutput(const String &name) const
{
    long i;
    for (i = 0; i < outputs.size(); i++)
    {
        if (outputs.get(i)->getName().equals(name))
        {
            return (int)i;
        }
    }
    return -1;
}

long PianoRollController::getOutputCount() const
{
    return outputs.size();
}

String PianoRollController::getOutputName(long index) const
{
    return outputs.get(index)->getName();
}

void PianoRollController::selectOutput(long index)
{
    if (playerRef == NULL)
    {
        return;
    }
    selectedOutput = (int)index;
    playerRef->setOutput(*outputs.get(index));
    roll.setOutputName(outputs.get(index)->getName());
    update();
}

void PianoRollController::selectEvent(long event)
{
    roll.selectEvent(event);
    if (!roll.isPlaying())
    {
        moveMusicToTheRoll();
    }
}

void PianoRollController::refuseOutputs(const String &reason)
{
    moreOutputs = FALSE;
    roll.setOutputNotice(reason);
}

void PianoRollController::setMoreOutputs(BOOLEAN inMoreOutputs)
{
    moreOutputs = inMoreOutputs;
}

void PianoRollController::requestOutputs()
{
    if (listenerRef != NULL)
    {
        listenerRef->outputsRequested();
    }
}

void PianoRollController::selectNextOutput()
{
    if (selectedOutput + 1 < outputs.size())
    {
        selectOutput(selectedOutput + 1);
    }
    else if (listenerRef != NULL && (moreOutputs || outputs.size() < 2))
    {
        requestOutputs();
    }
    else if (outputs.size() > 1)
    {
        selectOutput(0);
    }
}

void PianoRollController::update()
{
    if (playerRef == NULL)
    {
        return;
    }
    playerRef->update();
    roll.setPlayback(playerRef->getPosition(), playerRef->getState() == MidiPlayerState::PLAYING,
                     playerRef->getState() == MidiPlayerState::PAUSED);
    if (pointed && roll.isPlaying() && pressed.getKind() == PianoRollPartKind::NONE)
    {
        // The notes move under a pointer that does not
        roll.setHovered(roll.findPart(roll.getPointerX(), roll.getPointerY()));
    }
}

BOOLEAN PianoRollController::isAnimated() const
{
    return playerRef != NULL && (playerRef->getState() == MidiPlayerState::PLAYING || roll.isPlaying());
}

void PianoRollController::dispose()
{
    if (playerRef != NULL)
    {
        playerRef->dispose();
    }
}

void PianoRollController::playOrPause()
{
    if (playerRef == NULL)
    {
        return;
    }
    if (playerRef->getState() == MidiPlayerState::PLAYING)
    {
        playerRef->pause();
    }
    else
    {
        playerRef->play();
    }
    update();
}

void PianoRollController::stop()
{
    if (playerRef != NULL)
    {
        playerRef->stop();
        roll.setFirstSecond(0.0);
        update();
    }
}

void PianoRollController::seek(double second)
{
    if (playerRef != NULL)
    {
        playerRef->seek(second);
        update();
    }
    else if (roll.isVertical())
    {
        roll.setPlayback(second, FALSE, FALSE);
    }
}

void PianoRollController::moveMusicToTheRoll()
{
    if (roll.isVertical() && roll.getFirstSecond() != roll.getPosition())
    {
        seek(roll.getFirstSecond());
    }
}

void PianoRollController::holdMusic()
{
    if (playerRef != NULL && playerRef->getState() == MidiPlayerState::PLAYING)
    {
        resumeAfterSeek = TRUE;
        playerRef->pause();
        update();
    }
}

BOOLEAN PianoRollController::processMousePressedEvent(const MouseEvent &e)
{
    if (e.getButton() != MouseEvent::BUTTON1)
    {
        return FALSE;
    }
    pressed = roll.findPart(e.getX(), e.getY());
    pressX = e.getX();
    pressY = e.getY();
    lastX = pressX;
    lastY = pressY;
    moved = FALSE;
    switch (pressed.getKind())
    {
    case PianoRollPartKind::VOLUME:
    case PianoRollPartKind::PAN:
        moveSlider(e.getX());
        break;
    case PianoRollPartKind::RULER:
        if (!roll.isVertical())
        {
            holdMusic();
            seek(roll.getSecondAt(e.getX(), e.getY()));
        }
        break;
    case PianoRollPartKind::MIXER_SCROLL:
    case PianoRollPartKind::TIME_SCROLL:
    case PianoRollPartKind::KEY_SCROLL:
        takeThumb(e.getX(), e.getY());
        break;
    default:
        break;
    }
    return TRUE;
}

void PianoRollController::takeThumb(double x, double y)
{
    const PianoRollBox thumb = roll.getThumbBox(pressed.getKind());
    const BOOLEAN upright = roll.isUpright(pressed.getKind());
    const double place = upright ? y : x;
    const double first = upright ? thumb.getY() : thumb.getX();
    const double size = upright ? thumb.getHeight() : thumb.getWidth();
    grip = place >= first && place < first + size ? place - first : 0.5 * size;
    takeTime();
    moveThumb(x, y);
}

void PianoRollController::moveThumb(double x, double y)
{
    roll.moveThumb(pressed.getKind(), (roll.isUpright(pressed.getKind()) ? y : x) - grip);
    moveMusicToTheRoll();
}

void PianoRollController::moveSlider(double x)
{
    const int value = roll.getSliderValueAt(pressed.getKind(), pressed.getTrack(), x);
    if (pressed.getKind() == PianoRollPartKind::VOLUME)
    {
        setVolume(pressed.getTrack(), value);
    }
    else
    {
        setPan(pressed.getTrack(), value);
    }
}

void PianoRollController::setVolume(int track, int value)
{
    roll.getTrack(track).setVolume(value);
    if (playerRef != NULL)
    {
        playerRef->setVolume(track, value);
    }
}

void PianoRollController::setPan(int track, int value)
{
    roll.getTrack(track).setPan(value);
    if (playerRef != NULL)
    {
        playerRef->setPan(track, value);
    }
}

void PianoRollController::takeTime()
{
    if (pressed.getKind() == PianoRollPartKind::MIXER_SCROLL || pressed.getKind() == PianoRollPartKind::KEY_SCROLL)
    {
        return;
    }
    if (roll.isVertical())
    {
        holdMusic();
    }
    else if (roll.isPlaying())
    {
        roll.setFollowing(FALSE);
    }
}

BOOLEAN PianoRollController::processMouseDraggedEvent(const MouseEvent &e)
{
    const double dx = e.getX() - lastX;
    const double dy = e.getY() - lastY;
    roll.setPointer(e.getX(), e.getY());
    switch (pressed.getKind())
    {
    case PianoRollPartKind::NONE:
        return FALSE;
    case PianoRollPartKind::VOLUME:
    case PianoRollPartKind::PAN:
        moveSlider(e.getX());
        break;
    case PianoRollPartKind::RULER:
        if (roll.isVertical())
        {
            dragNotes(e.getX(), e.getY(), dx, dy);
        }
        else
        {
            seek(roll.getSecondAt(e.getX(), e.getY()));
        }
        break;
    case PianoRollPartKind::MIXER_SCROLL:
    case PianoRollPartKind::TIME_SCROLL:
    case PianoRollPartKind::KEY_SCROLL:
        moveThumb(e.getX(), e.getY());
        break;
    case PianoRollPartKind::MIXER:
        roll.moveMixer(-dx);
        break;
    case PianoRollPartKind::KEYS:
        moveKeys(roll.isVertical() ? dx : dy);
        break;
    case PianoRollPartKind::NOTES:
    case PianoRollPartKind::NOTE:
    case PianoRollPartKind::MARKERS:
    case PianoRollPartKind::MARKER:
        dragNotes(e.getX(), e.getY(), dx, dy);
        break;
    default:
        return FALSE;
    }
    lastX = e.getX();
    lastY = e.getY();
    return TRUE;
}

void PianoRollController::dragNotes(double x, double y, double dx, double dy)
{
    if (moved)
    {
        roll.moveNotes(dx, dy);
        moveMusicToTheRoll();
        return;
    }
    if (Math::abs(x - pressX) > CLICK_DISTANCE || Math::abs(y - pressY) > CLICK_DISTANCE)
    {
        moved = TRUE;
        takeTime();
        roll.moveNotes(x - pressX, y - pressY);
        moveMusicToTheRoll();
    }
}

void PianoRollController::moveKeys(double pixels)
{
    roll.moveNotes(roll.isVertical() ? pixels : 0.0, roll.isVertical() ? 0.0 : pixels);
}

BOOLEAN PianoRollController::processMouseReleasedEvent(const MouseEvent &e)
{
    const PianoRollPart part = pressed;
    pressed = PianoRollPart(PianoRollPartKind::NONE, -1, -1);
    if (part.getKind() == PianoRollPartKind::NONE)
    {
        return FALSE;
    }
    if (resumeAfterSeek)
    {
        resumeAfterSeek = FALSE;
        playerRef->play();
        update();
    }
    if (!moved && roll.findPart(e.getX(), e.getY()).isSameAs(part))
    {
        click(part);
    }
    return TRUE;
}

void PianoRollController::click(const PianoRollPart &part)
{
    switch (part.getKind())
    {
    case PianoRollPartKind::SHOW_ALL:
        roll.showAll(TRUE);
        break;
    case PianoRollPartKind::SHOW_NONE:
        roll.showAll(FALSE);
        break;
    case PianoRollPartKind::VERTICAL_LAYOUT:
        roll.setVertical(!roll.isVertical());
        break;
    case PianoRollPartKind::PLAY:
        playOrPause();
        break;
    case PianoRollPartKind::STOP:
        stop();
        break;
    case PianoRollPartKind::TIME_ZOOM_OUT:
        zoomTime(1.0 / ZOOM_STEP);
        break;
    case PianoRollPartKind::TIME_ZOOM_IN:
        zoomTime(ZOOM_STEP);
        break;
    case PianoRollPartKind::KEY_ZOOM_OUT:
        zoomKeys(1.0 / ZOOM_STEP);
        break;
    case PianoRollPartKind::KEY_ZOOM_IN:
        zoomKeys(ZOOM_STEP);
        break;
    case PianoRollPartKind::FIT:
        roll.fit();
        break;
    case PianoRollPartKind::FOLLOW:
        if (!roll.isVertical())
        {
            roll.setFollowing(!roll.isFollowing());
        }
        break;
    case PianoRollPartKind::RULER:
        if (roll.isVertical())
        {
            seek(roll.getSecondAt(pressX, pressY));
        }
        break;
    case PianoRollPartKind::OUTPUT:
        selectNextOutput();
        break;
    case PianoRollPartKind::NOTE:
        pick(roll.getTrack(part.getTrack()).getNote(part.getElement()).getEvent());
        break;
    case PianoRollPartKind::MARKER:
        pick(roll.getTrack(part.getTrack()).getMarker(part.getElement()).getEvent());
        break;
    default:
        clickTrack(part);
        break;
    }
}

void PianoRollController::clickTrack(const PianoRollPart &part)
{
    if (part.getTrack() < 0)
    {
        return;
    }
    PianoRollTrack &track = roll.getTrack(part.getTrack());
    switch (part.getKind())
    {
    case PianoRollPartKind::TRACK:
        track.setVisible(!track.isVisible());
        break;
    case PianoRollPartKind::MUTE:
        track.setMuted(!track.isMuted());
        mix();
        break;
    case PianoRollPartKind::SOLO:
        track.setSoloed(!track.isSoloed());
        mix();
        break;
    case PianoRollPartKind::VOLUME_VALUE:
        setVolume(part.getTrack(), PianoRollTrack::OF_THE_MUSIC);
        break;
    case PianoRollPartKind::PAN_VALUE:
        setPan(part.getTrack(), PianoRollTrack::OF_THE_MUSIC);
        break;
    default:
        break;
    }
}

void PianoRollController::mix()
{
    int i;
    for (i = 0; playerRef != NULL && i < roll.getTrackCount(); i++)
    {
        playerRef->setAudible(i, roll.isAudible(i));
    }
}

void PianoRollController::pick(long event)
{
    roll.selectEvent(event);
    if (listenerRef != NULL)
    {
        listenerRef->eventPicked(event);
    }
}

void PianoRollController::zoomTime(double factor)
{
    const double first = roll.getFirstSecond();
    const double span = roll.getTimeSpan();
    const BOOLEAN seen = roll.getPosition() >= first && roll.getPosition() <= first + span;
    roll.zoomTime(factor, seen ? roll.getPosition() : first + 0.5 * span);
}

void PianoRollController::zoomKeys(double factor)
{
    const PianoRollBox notes = roll.getNotesBox();
    roll.zoomKeys(factor, notes.getX() + 0.5 * notes.getWidth(), notes.getY() + 0.5 * notes.getHeight());
}

BOOLEAN PianoRollController::processMouseMovedEvent(const MouseEvent &e)
{
    const PianoRollPart part = roll.findPart(e.getX(), e.getY());
    pointed = TRUE;
    roll.setPointer(e.getX(), e.getY());
    if (part.isSameAs(roll.getHovered()))
    {
        // The text beside the pointer goes with it
        return roll.getPointerText().length() > 0;
    }
    roll.setHovered(part);
    return TRUE;
}

BOOLEAN PianoRollController::processMouseExitedEvent()
{
    pointed = FALSE;
    if (roll.getHovered().getKind() == PianoRollPartKind::NONE)
    {
        return FALSE;
    }
    roll.setHovered(PianoRollPart(PianoRollPartKind::NONE, -1, -1));
    return TRUE;
}

BOOLEAN PianoRollController::processMouseWheelEvent(const MouseEvent &e)
{
    const PianoRollPart part = roll.findPart(e.getX(), e.getY());
    const double factor = e.getClicks() > 0 ? 1.0 / ZOOM_STEP : ZOOM_STEP;
    if (e.getClicks() == 0)
    {
        return FALSE;
    }
    switch (part.getKind())
    {
    case PianoRollPartKind::NOTES:
    case PianoRollPartKind::NOTE:
        if ((e.getModifiers() & MouseEvent::CTRL_DOWN_MASK) != 0)
        {
            roll.zoomKeys(factor, e.getX(), e.getY());
        }
        else
        {
            roll.zoomTime(factor, roll.getSecondAt(e.getX(), e.getY()));
        }
        return TRUE;
    case PianoRollPartKind::KEYS:
        roll.zoomKeys(factor, e.getX(), e.getY());
        return TRUE;
    case PianoRollPartKind::KEY_SCROLL:
        moveKeys(-WHEEL_SCROLL * e.getClicks());
        return TRUE;
    case PianoRollPartKind::RULER:
    case PianoRollPartKind::MARKERS:
    case PianoRollPartKind::MARKER:
    case PianoRollPartKind::TIME_SCROLL:
        scrollTime((roll.isVertical() ? -WHEEL_SCROLL : WHEEL_SCROLL) * e.getClicks());
        return TRUE;
    default:
        if (!roll.getMixerPanelBox().contains(e.getX(), e.getY()))
        {
            return FALSE;
        }
        roll.moveMixer(WHEEL_SCROLL * e.getClicks());
        return TRUE;
    }
}

BOOLEAN PianoRollController::processSidewaysWheel(double y, double pixels)
{
    if (roll.getMixerPanelBox().contains(0.0, y))
    {
        roll.moveMixer(pixels);
    }
    else if (roll.isVertical())
    {
        moveKeys(-pixels);
    }
    else
    {
        scrollTime(pixels);
    }
    return TRUE;
}

void PianoRollController::scrollTime(double pixels)
{
    if (roll.isVertical())
    {
        roll.moveNotes(0.0, pixels);
        moveMusicToTheRoll();
        return;
    }
    if (roll.isPlaying())
    {
        roll.setFollowing(FALSE);
    }
    roll.moveNotes(-pixels, 0.0);
}

void PianoRollController::moveInTime(double seconds)
{
    seek(roll.getPosition() + seconds);
    roll.reveal(roll.getPosition());
}

BOOLEAN PianoRollController::processKeyPressedEvent(const KeyEvent &e)
{
    switch (e.getKeycode())
    {
    case KeyEvent::KEY_SPACE:
        playOrPause();
        return TRUE;
    case KeyEvent::KEY_HOME:
        stop();
        return TRUE;
    case KeyEvent::KEY_LEFT:
        if (roll.isVertical())
        {
            moveKeys(KEY_STEP);
        }
        else
        {
            moveInTime(-1.0);
        }
        return TRUE;
    case KeyEvent::KEY_RIGHT:
        if (roll.isVertical())
        {
            moveKeys(-KEY_STEP);
        }
        else
        {
            moveInTime(1.0);
        }
        return TRUE;
    case KeyEvent::KEY_UP:
        if (roll.isVertical())
        {
            moveInTime(1.0);
        }
        else
        {
            moveKeys(KEY_STEP);
        }
        return TRUE;
    case KeyEvent::KEY_DOWN:
        if (roll.isVertical())
        {
            moveInTime(-1.0);
        }
        else
        {
            moveKeys(-KEY_STEP);
        }
        return TRUE;
    case KeyEvent::KEY_MINUS:
        zoomTime(1.0 / ZOOM_STEP);
        return TRUE;
    case KeyEvent::KEY_EQUALS:
        zoomTime(ZOOM_STEP);
        return TRUE;
    default:
        return FALSE;
    }
}
