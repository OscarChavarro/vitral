#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewController.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewListener.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiLiveEngine.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"

static const int VELOCITY = 110;
static const int PROGRAM_CHANNEL = 0;
/// The rows of the list that a click of the wheel moves
static const int WHEEL_ROWS = 3;
/// The highest sample of a silence
static const double SILENT_SAMPLE = 0.0005;
/// The seconds after a press in which its sound may be on its way
static const double LATENCY = 0.5;

const Class FmInstrumentViewController::CLASS = {"FmInstrumentViewController", &Controller::CLASS};

const Class *FmInstrumentViewController::getClass() const
{
    return &CLASS;
}

FmInstrumentViewController::FmInstrumentViewController(FmInstrumentView &inView, MidiLiveEngine *inEngine)
    : view(inView), engine(inEngine), listener(NULL),
      pressed(FmInstrumentViewPart::of(FmInstrumentViewPartKind::NONE, -1)), pointedKey(-1), grip(0.0),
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

void FmInstrumentViewController::setListener(FmInstrumentViewListener *inListener)
{
    listener = inListener;
}

void FmInstrumentViewController::update(double second)
{
    int i;

    const double passed = lastSecond < 0.0 ? 0.0 : Math::max(0.0, second - lastSecond);
    lastSecond = second;
    secondsSincePress += passed;
    view.getMonitor().advance(passed);
    heard = FALSE;
    if (engine == NULL)
    {
        return;
    }
    double *wave = view.getWave();
    engine->readWave(wave, FmInstrumentView::WAVE_SAMPLES);
    view.setWaveRate(engine->getSampleRate());
    for (i = 0; i < FmInstrumentView::WAVE_SAMPLES; i++)
    {
        heard = heard || Math::abs(wave[i]) > SILENT_SAMPLE;
    }
}

BOOLEAN FmInstrumentViewController::isAnimated() const
{
    return heard || view.getMonitor().isActive() || secondsSincePress < LATENCY;
}

void FmInstrumentViewController::dispose()
{
    if (engine != NULL)
    {
        engine->stop();
    }
}

void FmInstrumentViewController::pressKey(int key)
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
    if (engine == NULL)
    {
        return;
    }
    if (!view.isPercussion())
    {
        engine->processEvent(
            MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, PROGRAM_CHANNEL, view.getInstrumentIndex(), 0));
    }
    engine->processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, channels[key], key, VELOCITY));
}

void FmInstrumentViewController::releaseKey(int key)
{
    if (key < 0 || !view.isSounding(key))
    {
        return;
    }
    view.releaseKey(key);
    if (engine != NULL)
    {
        engine->processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, channels[key], key, 0));
    }
}

BOOLEAN FmInstrumentViewController::releaseKeys()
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

void FmInstrumentViewController::pick(int instrument, const FmInstrumentPart &part)
{
    if (instrument < 0 || instrument >= (int)view.getBank().getInstrumentCount())
    {
        return;
    }
    view.select(instrument, part);
    if (listener != NULL)
    {
        listener->instrumentPartPicked(instrument, part);
    }
}

void FmInstrumentViewController::pickNeighbor(int distance)
{
    const int row = view.getInstrumentIndex() - view.getListStart() + distance;
    if (row >= 0 && row < view.getListSize())
    {
        pick(view.getListStart() + row, FmInstrumentPart::ofInstrument());
    }
}

BOOLEAN FmInstrumentViewController::processMousePressedEvent(const MouseEvent &e)
{
    if (e.getButton() != MouseEvent::BUTTON1)
    {
        return FALSE;
    }
    pressed = view.findPart(e.getX(), e.getY());
    if (pressed.getKind() == FmInstrumentViewPartKind::KEY)
    {
        pointedKey = pressed.getIndex();
        pressKey(pointedKey);
    }
    else if (pressed.getKind() == FmInstrumentViewPartKind::LIST_SCROLL)
    {
        // The thumb is taken where it is pressed; a press out of it brings its middle to the pointer
        const PianoRollBox thumb = view.getListThumbBox();
        grip = thumb.contains(e.getX(), e.getY()) ? e.getY() - thumb.getY() : 0.5 * thumb.getHeight();
        view.moveListThumb(e.getY() - grip);
    }
    return TRUE;
}

BOOLEAN FmInstrumentViewController::processMouseDraggedEvent(const MouseEvent &e)
{
    if (pressed.getKind() == FmInstrumentViewPartKind::LIST_SCROLL)
    {
        view.moveListThumb(e.getY() - grip);
        return TRUE;
    }
    if (pressed.getKind() != FmInstrumentViewPartKind::KEY)
    {
        return FALSE;
    }
    const FmInstrumentViewPart part = view.findPart(e.getX(), e.getY());
    const int key = part.getKind() == FmInstrumentViewPartKind::KEY ? part.getIndex() : -1;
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

BOOLEAN FmInstrumentViewController::processMouseReleasedEvent(const MouseEvent &e)
{
    const FmInstrumentViewPart part = pressed;
    pressed = FmInstrumentViewPart::of(FmInstrumentViewPartKind::NONE, -1);
    if (part.getKind() == FmInstrumentViewPartKind::KEY)
    {
        releaseKey(pointedKey);
        pointedKey = -1;
        return TRUE;
    }
    if (part.getKind() == FmInstrumentViewPartKind::NONE || !view.findPart(e.getX(), e.getY()).isSameAs(part))
    {
        return FALSE;
    }
    click(part);
    return TRUE;
}

void FmInstrumentViewController::click(const FmInstrumentViewPart &part)
{
    switch (part.getKind())
    {
    case FmInstrumentViewPartKind::PROGRAMS:
        if (view.isPercussion())
        {
            pick(0, FmInstrumentPart::ofInstrument());
        }
        break;
    case FmInstrumentViewPartKind::PERCUSSIONS:
        if (!view.isPercussion())
        {
            pick((int)view.getBank().getProgramCount(), FmInstrumentPart::ofInstrument());
        }
        break;
    case FmInstrumentViewPartKind::PREVIOUS:
        pickNeighbor(-1);
        break;
    case FmInstrumentViewPartKind::NEXT:
        pickNeighbor(1);
        break;
    case FmInstrumentViewPartKind::INSTRUMENT:
        pick(part.getIndex(), FmInstrumentPart::ofInstrument());
        break;
    case FmInstrumentViewPartKind::VOICE:
        view.setVoice(part.getIndex());
        break;
    case FmInstrumentViewPartKind::DIAGRAM:
        pick(view.getInstrumentIndex(), part.getElement());
        break;
    case FmInstrumentViewPartKind::OCTAVE_DOWN:
        view.moveTypingOctave(-1);
        break;
    case FmInstrumentViewPartKind::OCTAVE_UP:
        view.moveTypingOctave(1);
        break;
    default:
        break;
    }
}

BOOLEAN FmInstrumentViewController::processMouseMovedEvent(const MouseEvent &e)
{
    const FmInstrumentViewPart part = view.findPart(e.getX(), e.getY());
    if (part.isSameAs(view.getHovered()))
    {
        return FALSE;
    }
    view.setHovered(part);
    return TRUE;
}

BOOLEAN FmInstrumentViewController::processMouseWheelEvent(const MouseEvent &e)
{
    if (e.getClicks() == 0 || e.getY() >= view.getMiddle() || e.getX() >= view.getListScrollBox().getRight())
    {
        return FALSE;
    }
    view.setFirstRow(view.getFirstRow() + WHEEL_ROWS * e.getClicks());
    return TRUE;
}

BOOLEAN FmInstrumentViewController::processKeyPressedEvent(const KeyEvent &e)
{
    switch (e.keycode)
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

BOOLEAN FmInstrumentViewController::processKeyReleasedEvent(const KeyEvent &e)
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
