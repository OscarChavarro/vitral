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

PianoRollController::PianoRollController(PianoRoll &inRoll, MidiPlayer *inPlayer)
    : roll(inRoll), player(inPlayer), outputs(), selectedOutput(-1), listener(NULL),
      pressed(PianoRollPartKind::NONE, -1, -1), pressX(0.0), pressY(0.0), lastX(0.0), lastY(0.0), grip(0.0),
      moved(FALSE), resumeAfterSeek(FALSE)
{
}

void PianoRollController::setListener(PianoRollListener *inListener)
{
    listener = inListener;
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

void PianoRollController::selectOutput(long index)
{
    if (player == NULL)
    {
        return;
    }
    selectedOutput = (int)index;
    player->setOutput(*outputs.get(index));
    roll.setOutputName(outputs.get(index)->getName());
    update();
}

void PianoRollController::refuseOutputs(const String &reason)
{
    roll.setOutputNotice(reason);
}

void PianoRollController::selectNextOutput()
{
    if (outputs.size() > 1)
    {
        selectOutput((selectedOutput + 1) % outputs.size());
    }
    else if (listener != NULL)
    {
        listener->outputsRequested();
    }
}

void PianoRollController::update()
{
    if (player == NULL)
    {
        return;
    }
    player->update();
    roll.setPlayback(player->getPosition(), player->getState() == MidiPlayerState::PLAYING,
                     player->getState() == MidiPlayerState::PAUSED);
}

BOOLEAN PianoRollController::isAnimated() const
{
    return player != NULL && (player->getState() == MidiPlayerState::PLAYING || roll.isPlaying());
}

void PianoRollController::dispose()
{
    if (player != NULL)
    {
        player->dispose();
    }
}

void PianoRollController::playOrPause()
{
    if (player == NULL)
    {
        return;
    }
    if (player->getState() == MidiPlayerState::PLAYING)
    {
        player->pause();
    }
    else
    {
        player->play();
    }
    update();
}

void PianoRollController::stop()
{
    if (player != NULL)
    {
        player->stop();
        roll.setFirstSecond(0.0);
        update();
    }
}

void PianoRollController::seek(double second)
{
    if (player != NULL)
    {
        player->seek(second);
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
        resumeAfterSeek = player != NULL && player->getState() == MidiPlayerState::PLAYING;
        if (resumeAfterSeek)
        {
            player->pause();
        }
        seek(roll.getSecondAt(e.getX()));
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
    const BOOLEAN vertical = pressed.getKind() == PianoRollPartKind::KEY_SCROLL;
    const double place = vertical ? y : x;
    const double first = vertical ? thumb.getY() : thumb.getX();
    const double size = vertical ? thumb.getHeight() : thumb.getWidth();
    grip = place >= first && place < first + size ? place - first : 0.5 * size;
    stopFollowing();
    roll.moveThumb(pressed.getKind(), place - grip);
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
    if (player != NULL)
    {
        player->setVolume(track, value);
    }
}

void PianoRollController::setPan(int track, int value)
{
    roll.getTrack(track).setPan(value);
    if (player != NULL)
    {
        player->setPan(track, value);
    }
}

void PianoRollController::stopFollowing()
{
    if (pressed.getKind() != PianoRollPartKind::MIXER_SCROLL && pressed.getKind() != PianoRollPartKind::KEY_SCROLL &&
        roll.isPlaying())
    {
        roll.setFollowing(FALSE);
    }
}

BOOLEAN PianoRollController::processMouseDraggedEvent(const MouseEvent &e)
{
    const double dx = e.getX() - lastX;
    const double dy = e.getY() - lastY;
    switch (pressed.getKind())
    {
    case PianoRollPartKind::NONE:
        return FALSE;
    case PianoRollPartKind::VOLUME:
    case PianoRollPartKind::PAN:
        moveSlider(e.getX());
        break;
    case PianoRollPartKind::RULER:
        seek(roll.getSecondAt(e.getX()));
        break;
    case PianoRollPartKind::MIXER_SCROLL:
    case PianoRollPartKind::TIME_SCROLL:
        roll.moveThumb(pressed.getKind(), e.getX() - grip);
        break;
    case PianoRollPartKind::KEY_SCROLL:
        roll.moveThumb(pressed.getKind(), e.getY() - grip);
        break;
    case PianoRollPartKind::MIXER:
        roll.moveMixer(-dx);
        break;
    case PianoRollPartKind::KEYS:
        roll.moveNotes(0.0, dy);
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
        return;
    }
    if (Math::abs(x - pressX) > CLICK_DISTANCE || Math::abs(y - pressY) > CLICK_DISTANCE)
    {
        moved = TRUE;
        stopFollowing();
        roll.moveNotes(x - pressX, y - pressY);
    }
}

BOOLEAN PianoRollController::processMouseReleasedEvent(const MouseEvent &e)
{
    const PianoRollPart part = pressed;
    pressed = PianoRollPart(PianoRollPartKind::NONE, -1, -1);
    if (part.getKind() == PianoRollPartKind::NONE)
    {
        return FALSE;
    }
    if (part.getKind() == PianoRollPartKind::RULER && resumeAfterSeek)
    {
        resumeAfterSeek = FALSE;
        player->play();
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
        roll.setFollowing(!roll.isFollowing());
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
    for (i = 0; player != NULL && i < roll.getTrackCount(); i++)
    {
        player->setAudible(i, roll.isAudible(i));
    }
}

void PianoRollController::pick(long event)
{
    roll.selectEvent(event);
    if (listener != NULL)
    {
        listener->eventPicked(event);
    }
}

void PianoRollController::zoomTime(double factor)
{
    const PianoRollBox notes = roll.getNotesBox();
    const double x = roll.getXOf(roll.getPosition());
    const BOOLEAN seen = x >= notes.getX() && x <= notes.getRight();
    roll.zoomTime(factor, seen ? roll.getPosition() : roll.getSecondAt(notes.getX() + 0.5 * notes.getWidth()));
}

void PianoRollController::zoomKeys(double factor)
{
    const PianoRollBox notes = roll.getNotesBox();
    roll.zoomKeys(factor, notes.getY() + 0.5 * notes.getHeight());
}

BOOLEAN PianoRollController::processMouseMovedEvent(const MouseEvent &e)
{
    const PianoRollPart part = roll.findPart(e.getX(), e.getY());
    if (part.isSameAs(roll.getHovered()))
    {
        return FALSE;
    }
    roll.setHovered(part);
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
            roll.zoomKeys(factor, e.getY());
        }
        else
        {
            roll.zoomTime(factor, roll.getSecondAt(e.getX()));
        }
        return TRUE;
    case PianoRollPartKind::KEYS:
        roll.zoomKeys(factor, e.getY());
        return TRUE;
    case PianoRollPartKind::KEY_SCROLL:
        roll.moveNotes(0.0, -WHEEL_SCROLL * e.getClicks());
        return TRUE;
    case PianoRollPartKind::RULER:
    case PianoRollPartKind::MARKERS:
    case PianoRollPartKind::MARKER:
    case PianoRollPartKind::TIME_SCROLL:
        scrollSideways(WHEEL_SCROLL * e.getClicks());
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
    else
    {
        scrollSideways(pixels);
    }
    return TRUE;
}

void PianoRollController::scrollSideways(double pixels)
{
    if (roll.isPlaying())
    {
        roll.setFollowing(FALSE);
    }
    roll.moveNotes(-pixels, 0.0);
}

BOOLEAN PianoRollController::processKeyPressedEvent(const KeyEvent &e)
{
    switch (e.keycode)
    {
    case KeyEvent::KEY_SPACE:
        playOrPause();
        return TRUE;
    case KeyEvent::KEY_HOME:
        stop();
        return TRUE;
    case KeyEvent::KEY_LEFT:
        seek(roll.getPosition() - 1.0);
        roll.reveal(roll.getPosition());
        return TRUE;
    case KeyEvent::KEY_RIGHT:
        seek(roll.getPosition() + 1.0);
        roll.reveal(roll.getPosition());
        return TRUE;
    case KeyEvent::KEY_UP:
        roll.moveNotes(0.0, KEY_STEP);
        return TRUE;
    case KeyEvent::KEY_DOWN:
        roll.moveNotes(0.0, -KEY_STEP);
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
