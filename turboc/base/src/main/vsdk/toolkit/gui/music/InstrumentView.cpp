#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/InstrumentView.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

static const double BUTTON_HEIGHT = 24.0;
static const double SMALL_BUTTON = 24.0;
static const double KIND_WIDTH = 84.0;
static const double TAB_WIDTH = 62.0;
static const double LIST_WIDTH = 200.0;
static const double NARROW_LIST_WIDTH = 130.0;
static const double NARROW_WIDTH = 640.0;
static const double MAXIMUM_PIANO_HEIGHT = 130.0;
static const double PIANO_PART = 0.42;
static const double MINIMUM_THUMB = 24.0;
static const int KEYS_OF_OCTAVE = 12;
static const int FIRST_OCTAVE = 24;
static const int LAST_OCTAVE = 84;
static const int FIRST_TYPING_OCTAVE = 48;
static const int BUTTON_COUNT = 6;
static const InstrumentViewPartKind BUTTONS[BUTTON_COUNT] = {
    InstrumentViewPartKind::PROGRAMS, InstrumentViewPartKind::PERCUSSIONS, InstrumentViewPartKind::PREVIOUS,
    InstrumentViewPartKind::NEXT,     InstrumentViewPartKind::OCTAVE_DOWN, InstrumentViewPartKind::OCTAVE_UP};

const double InstrumentView::BAR_HEIGHT = 34.0;
const double InstrumentView::ROW_HEIGHT = 18.0;
const double InstrumentView::SCROLL_SIZE = 12.0;
const double InstrumentView::GAP = 6.0;
const double InstrumentView::TITLE_HEIGHT = 20.0;
const double InstrumentView::FIELD_HEIGHT = 16.0;

InstrumentView::InstrumentView(const String &inTitle)
    : title(inTitle), width(0.0), height(0.0), instrumentIndex(0),
      hovered(InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1)), firstRow(0), revealing(TRUE),
      typingOctave(FIRST_TYPING_OCTAVE), shownKey(FIRST_KEY), wave(new double[WAVE_SAMPLES]), waveRate(44100)
{
    int i;

    for (i = 0; i < GeneralMidi::KEYS; i++)
    {
        sounding[i] = FALSE;
    }
    for (i = 0; i < WAVE_SAMPLES; i++)
    {
        wave[i] = 0.0;
    }
}

InstrumentView::~InstrumentView()
{
    delete[] wave;
}

int InstrumentView::getInstrumentCount() const
{
    return getProgramCount() + getPercussionCount();
}

BOOLEAN InstrumentView::isPercussion() const
{
    return instrumentIndex >= getProgramCount();
}

int InstrumentView::getPercussionKey() const
{
    return getFirstPercussionKey() + instrumentIndex - getProgramCount();
}

void InstrumentView::setHovered(const InstrumentViewPart &part)
{
    hovered = part;
}

void InstrumentView::selectElement(int inInstrument, int element)
{
    if (inInstrument < 0 || inInstrument >= getInstrumentCount())
    {
        return;
    }
    if (inInstrument != instrumentIndex)
    {
        instrumentIndex = inInstrument;
        shownKey = isPercussion() ? getPercussionKey() : FIRST_KEY;
        revealing = TRUE;
        showInstrument();
    }
    showElement(element);
}

int InstrumentView::getListStart() const
{
    return isPercussion() ? getProgramCount() : 0;
}

int InstrumentView::getListSize() const
{
    return isPercussion() ? getPercussionCount() : getProgramCount();
}

int InstrumentView::getVisibleRows() const
{
    return Math::max(1, (int)Math::floor(getListBox().getHeight() / ROW_HEIGHT));
}

void InstrumentView::setFirstRow(int row)
{
    firstRow = Math::max(0, Math::min(getListSize() - getVisibleRows(), row));
}

String InstrumentView::getInstrumentText(int index) const
{
    const int programs = getProgramCount();
    String text = String::valueOf(index < programs ? index : getFirstPercussionKey() + index - programs);

    text += "  ";
    text += getInstrumentName(index);
    return text;
}

String InstrumentView::getInstrumentTitle() const
{
    return getInstrumentText(instrumentIndex);
}

void InstrumentView::moveTypingOctave(int octaves)
{
    typingOctave = Math::max(FIRST_OCTAVE, Math::min(LAST_OCTAVE, typingOctave + octaves * KEYS_OF_OCTAVE));
}

BOOLEAN InstrumentView::hasSound(int key) const
{
    return key >= 0 && key < GeneralMidi::KEYS && (!isPercussion() || hasPercussion(key));
}

BOOLEAN InstrumentView::isSounding(int key) const
{
    return sounding[key];
}

void InstrumentView::pressKey(int key)
{
    if (isPercussion() && hasPercussion(key))
    {
        const int struck = getProgramCount() + key - getFirstPercussionKey();
        if (struck != instrumentIndex)
        {
            selectElement(struck, WHOLE_INSTRUMENT);
        }
    }
    sounding[key] = TRUE;
    shownKey = key;
    startMonitor(key);
}

void InstrumentView::releaseKey(int key)
{
    sounding[key] = FALSE;
    if (key == shownKey)
    {
        releaseMonitor();
    }
}

void InstrumentView::setShownKey(int key)
{
    shownKey = key;
}

void InstrumentView::setWaveRate(long rate)
{
    waveRate = rate;
}

int InstrumentView::getFirstShownSample() const
{
    int i;

    const int last = WAVE_SAMPLES - SHOWN_SAMPLES;
    double highest = 0.0;
    for (i = 0; i < WAVE_SAMPLES; i++)
    {
        highest = Math::max(highest, wave[i]);
    }
    int found = last;
    BOOLEAN under = FALSE;
    BOOLEAN atTheTop = FALSE;
    int crossing = last;
    // The last crossing before a sample near the maximum, which a wave with many crossings has once in its period
    for (i = 1; i <= last; i++)
    {
        if (wave[i - 1] <= 0.0 && wave[i] > 0.0)
        {
            crossing = i;
            under = TRUE;
        }
        atTheTop = wave[i] > 0.9 * highest;
        if (under && atTheTop)
        {
            found = crossing;
            under = FALSE;
        }
    }
    return found;
}

void InstrumentView::reshape(double inWidth, double inHeight)
{
    width = inWidth;
    height = inHeight;
    if (revealing && getListBox().getHeight() > 0.0)
    {
        revealing = FALSE;
        const int row = instrumentIndex - getListStart();
        if (row < firstRow || row >= firstRow + getVisibleRows())
        {
            firstRow = row - getVisibleRows() / 2;
        }
    }
    setFirstRow(firstRow);
}

double InstrumentView::getMiddle() const
{
    return Math::floor(0.5 * height);
}

PianoRollBox InstrumentView::boxOf(double x, double y, double boxWidth, double boxHeight)
{
    return PianoRollBox(x, y, Math::max(0.0, boxWidth), Math::max(0.0, boxHeight));
}

BOOLEAN InstrumentView::isNarrow() const
{
    return width < NARROW_WIDTH;
}

double InstrumentView::getListWidth() const
{
    return isNarrow() ? NARROW_LIST_WIDTH : LIST_WIDTH;
}

PianoRollBox InstrumentView::getListBox() const
{
    return boxOf(0.0, BAR_HEIGHT, getListWidth() - SCROLL_SIZE, getMiddle() - BAR_HEIGHT);
}

PianoRollBox InstrumentView::getListScrollBox() const
{
    return boxOf(getListWidth() - SCROLL_SIZE, BAR_HEIGHT, SCROLL_SIZE, getMiddle() - BAR_HEIGHT);
}

PianoRollBox InstrumentView::getListThumbBox() const
{
    const PianoRollBox bar = getListScrollBox();
    const int rows = getVisibleRows();
    const int size = getListSize();
    if (rows >= size)
    {
        return bar;
    }
    const double thumb =
        Math::min(bar.getHeight(), Math::max(MINIMUM_THUMB, bar.getHeight() * rows / size));
    return boxOf(bar.getX(), bar.getY() + (bar.getHeight() - thumb) * firstRow / (size - rows), bar.getWidth(), thumb);
}

void InstrumentView::moveListThumb(double y)
{
    const PianoRollBox bar = getListScrollBox();
    const double way = bar.getHeight() - getListThumbBox().getHeight();
    if (way > 0.0)
    {
        setFirstRow((int)Math::round((y - bar.getY()) / way * (getListSize() - getVisibleRows())));
    }
}

PianoRollBox InstrumentView::getRowBox(int index) const
{
    const PianoRollBox list = getListBox();
    return PianoRollBox(list.getX(), list.getY() + (index - getListStart() - firstRow) * ROW_HEIGHT, list.getWidth(),
                        ROW_HEIGHT);
}

PianoRollBox InstrumentView::getButtonBox(InstrumentViewPartKind kind) const
{
    const double y = 0.5 * (BAR_HEIGHT - BUTTON_HEIGHT);
    switch (kind)
    {
    case InstrumentViewPartKind::PROGRAMS:
        return PianoRollBox(GAP, y, KIND_WIDTH, BUTTON_HEIGHT);
    case InstrumentViewPartKind::PERCUSSIONS:
        return PianoRollBox(GAP + KIND_WIDTH + 2.0, y, KIND_WIDTH, BUTTON_HEIGHT);
    case InstrumentViewPartKind::PREVIOUS:
        return PianoRollBox(3.0 * GAP + 2.0 * KIND_WIDTH, y, SMALL_BUTTON, BUTTON_HEIGHT);
    case InstrumentViewPartKind::NEXT:
        return PianoRollBox(3.0 * GAP + 2.0 * KIND_WIDTH + SMALL_BUTTON + 2.0, y, SMALL_BUTTON, BUTTON_HEIGHT);
    case InstrumentViewPartKind::OCTAVE_DOWN:
        return PianoRollBox(GAP, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
    case InstrumentViewPartKind::OCTAVE_UP:
        return PianoRollBox(GAP + SMALL_BUTTON + 2.0, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
    default:
        return PianoRollBox(0.0, 0.0, 0.0, 0.0);
    }
}

PianoRollBox InstrumentView::getTabBox(int index) const
{
    return PianoRollBox(width - GAP - (getTabCount() - index) * (TAB_WIDTH + 2.0), 0.5 * (BAR_HEIGHT - BUTTON_HEIGHT),
                        TAB_WIDTH, BUTTON_HEIGHT);
}

PianoRollBox InstrumentView::getDiagramBox() const
{
    return boxOf(getListWidth(), BAR_HEIGHT, width - getListWidth(), getMiddle() - BAR_HEIGHT);
}

double InstrumentView::getPianoHeight() const
{
    return Math::min(MAXIMUM_PIANO_HEIGHT, PIANO_PART * (height - getMiddle() - BAR_HEIGHT));
}

PianoRollBox InstrumentView::getSoundBox() const
{
    const double top = getMiddle() + BAR_HEIGHT;
    return boxOf(0.0, top, width, height - top - getPianoHeight() - GAP);
}

PianoKeyboard InstrumentView::getKeyboard() const
{
    const double pianoHeight = Math::max(0.0, getPianoHeight());
    return PianoKeyboard(PianoRollBox(0.0, height - pianoHeight, width, pianoHeight),
                         isPercussion() ? FIRST_KEY : typingOctave + KEYS_OF_OCTAVE);
}

String InstrumentView::getTypingLetter(int key) const
{
    return PianoTypingKeys::getLetter(key - typingOctave);
}

InstrumentViewPart InstrumentView::findPart(double x, double y) const
{
    int i;

    for (i = 0; i < BUTTON_COUNT; i++)
    {
        if (getButtonBox(BUTTONS[i]).contains(x, y))
        {
            return InstrumentViewPart::of(BUTTONS[i], -1);
        }
    }
    for (i = 0; i < getTabCount(); i++)
    {
        if (getTabBox(i).contains(x, y))
        {
            return InstrumentViewPart::of(InstrumentViewPartKind::TAB, i);
        }
    }
    if (getListScrollBox().contains(x, y))
    {
        return InstrumentViewPart::of(InstrumentViewPartKind::LIST_SCROLL, -1);
    }
    if (getListBox().contains(x, y))
    {
        const int row = firstRow + (int)Math::floor((y - getListBox().getY()) / ROW_HEIGHT);
        return row < getListSize() && getRowBox(getListStart() + row).getBottom() <= getMiddle()
                   ? InstrumentViewPart::of(InstrumentViewPartKind::INSTRUMENT, getListStart() + row)
                   : InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1);
    }
    if (getDiagramBox().contains(x, y))
    {
        const int element = findElement(x, y);
        return element == WHOLE_INSTRUMENT ? InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1)
                                           : InstrumentViewPart::of(InstrumentViewPartKind::DIAGRAM, element);
    }
    if (getSoundBox().contains(x, y))
    {
        return InstrumentViewPart::of(InstrumentViewPartKind::WAVE, -1);
    }
    const int key = getKeyboard().findKey(x, y);
    return key >= 0 ? InstrumentViewPart::of(InstrumentViewPartKind::KEY, key)
                    : InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1);
}

String InstrumentView::describe() const
{
    String text;

    switch (hovered.getKind())
    {
    case InstrumentViewPartKind::INSTRUMENT:
        return getInstrumentText(hovered.getIndex());
    case InstrumentViewPartKind::KEY:
        return describeKey(hovered.getIndex());
    case InstrumentViewPartKind::WAVE:
        text = "The wave that is heard, ";
        text += String::valueOf(Math::round(1000.0 * SHOWN_SAMPLES / waveRate));
        text += " ms of it";
        return text;
    case InstrumentViewPartKind::DIAGRAM:
        return describeElement(hovered.getIndex());
    default:
        return isPercussion() ? "Each key of the piano plays an instrument of the percussion"
                              : "Play with the pointer, or with the keys Z to M and Q to P; the arrows change octave "
                                "and instrument";
    }
}

String InstrumentView::describeKey(int key) const
{
    String text;

    if (!isPercussion())
    {
        text = GeneralMidi::getNoteName(key);
        text += ", key ";
        text += String::valueOf(key);
        return text;
    }
    if (hasPercussion(key))
    {
        return getInstrumentText(getProgramCount() + key - getFirstPercussionKey());
    }
    text = "key ";
    text += String::valueOf(key);
    text += ", without an instrument";
    return text;
}
