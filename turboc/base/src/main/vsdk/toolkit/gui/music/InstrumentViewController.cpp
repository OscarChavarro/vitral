#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/InstrumentView.h"
#include "vsdk/toolkit/gui/music/InstrumentViewController.h"
#include "vsdk/toolkit/gui/music/InstrumentViewListener.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiLiveEngine.h"

static const int VELOCITY = 110;
static const int PROGRAM_CHANNEL = 0;
/// The rows of the list that a click of the wheel moves
static const int WHEEL_ROWS = 3;
/// The highest sample of a silence
static const double SILENT_SAMPLE = 0.0005;
/// The seconds after a press in which its sound may be on its way
static const double LATENCY = 0.5;

const Class InstrumentViewController::CLASS = {"InstrumentViewController", &Controller::CLASS};

const Class *InstrumentViewController::getClass() const
{
    return &CLASS;
}

InstrumentViewController::InstrumentViewController(InstrumentView &inView, MidiLiveEngine *inEngineRef)
    : view(inView), engineRef(inEngineRef), listenerRef(NULL),
      pressed(InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1)), pointedKey(-1), grip(0.0),
      lastSecond(-1.0), secondsSincePress(LATENCY), heard(FALSE)
{
    int i;

    for (i = 0; i < PianoTypingKeys::getSemitoneCount(); i++)
    {
        typedKeys.add(-1);
    }
    for (i = 0; i < GeneralMidi::KEYS; i++)
    {
        channels[i] = PROGRAM_CHANNEL;
    }
}

void InstrumentViewController::setListener(InstrumentViewListener *inListenerRef)
{
    listenerRef = inListenerRef;
}

void InstrumentViewController::update(double second)
{
    int i;

    const double passed = lastSecond < 0.0 ? 0.0 : Math::max(0.0, second - lastSecond);
    lastSecond = second;
    secondsSincePress += passed;
    view.advanceMonitor(passed);
    heard = FALSE;
    if (engineRef == NULL)
    {
        return;
    }
    /// BORROW: result of `InstrumentView::getWave`; valid in this function; never deleted here.
    double *waveRef = view.getWave();
    engineRef->readWave(waveRef, InstrumentView::WAVE_SAMPLES);
    view.setWaveRate(engineRef->getSampleRate());
    for (i = 0; i < InstrumentView::WAVE_SAMPLES; i++)
    {
        heard = heard || Math::abs(waveRef[i]) > SILENT_SAMPLE;
    }
}

BOOLEAN InstrumentViewController::isAnimated() const
{
    return heard || view.isMonitorActive() || secondsSincePress < LATENCY;
}

void InstrumentViewController::dispose()
{
    if (engineRef != NULL)
    {
        engineRef->stop();
    }
}

void InstrumentViewController::pressKey(int key)
{
    if (!view.hasSound(key) || view.isSounding(key))
    {
        return;
    }
    if (!isAnimated())
    {
        // The clock was not read while nothing moved
        lastSecond = -1.0;
    }
    view.pressKey(key);
    secondsSincePress = 0.0;
    channels[key] = view.isPercussion() ? GeneralMidi::PERCUSSION_CHANNEL : PROGRAM_CHANNEL;
    if (engineRef == NULL)
    {
        return;
    }
    if (!view.isPercussion())
    {
        engineRef->processEvent(
            MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, PROGRAM_CHANNEL, view.getInstrumentIndex(), 0));
    }
    engineRef->processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, channels[key], key, VELOCITY));
}

void InstrumentViewController::releaseKey(int key)
{
    if (key < 0 || !view.isSounding(key))
    {
        return;
    }
    view.releaseKey(key);
    if (engineRef != NULL)
    {
        engineRef->processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, channels[key], key, 0));
    }
}

BOOLEAN InstrumentViewController::releaseKeys()
{
    int key;
    int i;

    BOOLEAN released = FALSE;
    for (key = 0; key < GeneralMidi::KEYS; key++)
    {
        released = released || view.isSounding(key);
        releaseKey(key);
    }
    for (i = 0; i < typedKeys.size(); i++)
    {
        typedKeys.get(i) = -1;
    }
    pointedKey = -1;
    return released;
}

void InstrumentViewController::pick(int instrument, int element)
{
    if (instrument < 0 || instrument >= view.getInstrumentCount())
    {
        return;
    }
    view.selectElement(instrument, element);
    if (listenerRef != NULL)
    {
        listenerRef->instrumentPartPicked(instrument, element);
    }
}

void InstrumentViewController::pickNeighbor(int distance)
{
    const int row = view.getInstrumentIndex() - view.getListStart() + distance;
    if (row >= 0 && row < view.getListSize())
    {
        pick(view.getListStart() + row, InstrumentView::WHOLE_INSTRUMENT);
    }
}

BOOLEAN InstrumentViewController::processMousePressedEvent(const MouseEvent &e)
{
    if (e.getButton() != MouseEvent::BUTTON1)
    {
        return FALSE;
    }
    pressed = view.findPart(e.getX(), e.getY());
    if (pressed.getKind() == InstrumentViewPartKind::KEY)
    {
        pointedKey = pressed.getIndex();
        pressKey(pointedKey);
    }
    else if (pressed.getKind() == InstrumentViewPartKind::LIST_SCROLL)
    {
        // The thumb is taken where it is pressed; a press out of it brings its middle to the pointer
        const PianoRollBox thumb = view.getListThumbBox();
        grip = thumb.contains(e.getX(), e.getY()) ? e.getY() - thumb.getY() : 0.5 * thumb.getHeight();
        view.moveListThumb(e.getY() - grip);
    }
    return TRUE;
}

BOOLEAN InstrumentViewController::processMouseDraggedEvent(const MouseEvent &e)
{
    if (pressed.getKind() == InstrumentViewPartKind::LIST_SCROLL)
    {
        view.moveListThumb(e.getY() - grip);
        return TRUE;
    }
    if (pressed.getKind() != InstrumentViewPartKind::KEY)
    {
        return FALSE;
    }
    const InstrumentViewPart part = view.findPart(e.getX(), e.getY());
    const int key = part.getKind() == InstrumentViewPartKind::KEY ? part.getIndex() : -1;
    if (key == pointedKey)
    {
        return FALSE;
    }
    releaseKey(pointedKey);
    pointedKey = key;
    pressKey(key);
    view.setHovered(part);
    return TRUE;
}

BOOLEAN InstrumentViewController::processMouseReleasedEvent(const MouseEvent &e)
{
    const InstrumentViewPart part = pressed;
    pressed = InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1);
    if (part.getKind() == InstrumentViewPartKind::KEY)
    {
        releaseKey(pointedKey);
        pointedKey = -1;
        return TRUE;
    }
    if (part.getKind() == InstrumentViewPartKind::NONE || !view.findPart(e.getX(), e.getY()).isSameAs(part))
    {
        return FALSE;
    }
    click(part);
    return TRUE;
}

void InstrumentViewController::click(const InstrumentViewPart &part)
{
    switch (part.getKind())
    {
    case InstrumentViewPartKind::PROGRAMS:
        if (view.isPercussion())
        {
            pick(0, InstrumentView::WHOLE_INSTRUMENT);
        }
        break;
    case InstrumentViewPartKind::PERCUSSIONS:
        if (!view.isPercussion())
        {
            pick(view.getProgramCount(), InstrumentView::WHOLE_INSTRUMENT);
        }
        break;
    case InstrumentViewPartKind::PREVIOUS:
        pickNeighbor(-1);
        break;
    case InstrumentViewPartKind::NEXT:
        pickNeighbor(1);
        break;
    case InstrumentViewPartKind::INSTRUMENT:
        pick(part.getIndex(), InstrumentView::WHOLE_INSTRUMENT);
        break;
    case InstrumentViewPartKind::TAB:
        view.setTab(part.getIndex());
        break;
    case InstrumentViewPartKind::DIAGRAM:
        pick(view.getInstrumentIndex(), part.getIndex());
        break;
    case InstrumentViewPartKind::OCTAVE_DOWN:
        view.moveTypingOctave(-1);
        break;
    case InstrumentViewPartKind::OCTAVE_UP:
        view.moveTypingOctave(1);
        break;
    default:
        break;
    }
}

BOOLEAN InstrumentViewController::processMouseMovedEvent(const MouseEvent &e)
{
    const InstrumentViewPart part = view.findPart(e.getX(), e.getY());
    if (part.isSameAs(view.getHovered()))
    {
        return FALSE;
    }
    view.setHovered(part);
    return TRUE;
}

BOOLEAN InstrumentViewController::processMouseWheelEvent(const MouseEvent &e)
{
    if (e.getClicks() == 0 || e.getY() >= view.getMiddle() || e.getX() >= view.getListScrollBox().getRight())
    {
        return FALSE;
    }
    view.setFirstRow(view.getFirstRow() + WHEEL_ROWS * e.getClicks());
    return TRUE;
}

BOOLEAN InstrumentViewController::processKeyPressedEvent(const KeyEvent &e)
{
    switch (e.getKeycode())
    {
    case KeyEvent::KEY_LEFT:
        view.moveTypingOctave(-1);
        return TRUE;
    case KeyEvent::KEY_RIGHT:
        view.moveTypingOctave(1);
        return TRUE;
    case KeyEvent::KEY_UP:
        pickNeighbor(-1);
        return TRUE;
    case KeyEvent::KEY_DOWN:
        pickNeighbor(1);
        return TRUE;
    default:
        break;
    }
    const int semitone = PianoTypingKeys::findSemitone(e);
    if (semitone < 0)
    {
        return FALSE;
    }
    if (typedKeys.get(semitone) < 0)
    {
        const int key = view.getTypingOctave() + semitone;
        if (key < GeneralMidi::KEYS)
        {
            typedKeys.get(semitone) = key;
            pressKey(key);
        }
    }
    return TRUE;
}

BOOLEAN InstrumentViewController::processKeyReleasedEvent(const KeyEvent &e)
{
    const int semitone = PianoTypingKeys::findSemitone(e);
    if (semitone < 0 || typedKeys.get(semitone) < 0)
    {
        return FALSE;
    }
    releaseKey(typedKeys.get(semitone));
    typedKeys.get(semitone) = -1;
    return TRUE;
}
