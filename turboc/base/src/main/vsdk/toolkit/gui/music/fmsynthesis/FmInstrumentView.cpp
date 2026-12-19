#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisterText.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

static const double BUTTON_HEIGHT = 24.0;
static const double SMALL_BUTTON = 24.0;
static const double TAB_WIDTH = 84.0;
static const double VOICE_WIDTH = 62.0;
static const double LIST_WIDTH = 200.0;
static const double NARROW_LIST_WIDTH = 130.0;
static const double NARROW_WIDTH = 640.0;
/// The pixels between the boxes of the diagram, for the arrows
static const double ARROW_WIDTH = 46.0;
static const double NARROW_ARROW_WIDTH = 22.0;
/// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
static const double FEEDBACK_HEIGHT = 26.0;
static const double BELOW_BOXES = 18.0;
static const double MAXIMUM_PIANO_HEIGHT = 130.0;
static const double PIANO_PART = 0.42;
static const double MINIMUM_THUMB = 24.0;
static const int KEYS_OF_OCTAVE = 12;
static const int FIRST_OCTAVE = 24;
static const int LAST_OCTAVE = 84;
static const int FIRST_TYPING_OCTAVE = 48;
static const int BUTTON_COUNT = 6;
static const FmInstrumentViewPartKind BUTTONS[BUTTON_COUNT] = {
    FmInstrumentViewPartKind::PROGRAMS, FmInstrumentViewPartKind::PERCUSSIONS, FmInstrumentViewPartKind::PREVIOUS,
    FmInstrumentViewPartKind::NEXT,     FmInstrumentViewPartKind::OCTAVE_DOWN, FmInstrumentViewPartKind::OCTAVE_UP};
static const char *const FIELD_TITLES[] = {"Flags",    "Attack, decay", "Sustain, release",
                                           "Waveform", "Scaling",       "Level"};

const double FmInstrumentView::BAR_HEIGHT = 34.0;
const double FmInstrumentView::ROW_HEIGHT = 18.0;
const double FmInstrumentView::SCROLL_SIZE = 12.0;
const double FmInstrumentView::GAP = 6.0;
const double FmInstrumentView::TITLE_HEIGHT = 20.0;
const double FmInstrumentView::FIELD_HEIGHT = 16.0;
const double FmInstrumentView::PRESSED_SECONDS = 1.0;
const double FmInstrumentView::RELEASED_SECONDS = 0.6;

FmInstrumentView::FmInstrumentView(const FmInstrumentBank &inBank, const String &inTitle)
    : bank(inBank), title(inTitle), width(0.0), height(0.0), instrumentIndex(0), voiceIndex(0),
      selected(FmInstrumentPart::ofInstrument()), hovered(FmInstrumentViewPart::of(FmInstrumentViewPartKind::NONE, -1)),
      firstRow(0), revealing(TRUE), typingOctave(FIRST_TYPING_OCTAVE), shownKey(FIRST_KEY), monitor(),
      wave(new double[WAVE_SAMPLES]), waveRate(44100)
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

FmInstrumentView::~FmInstrumentView()
{
    delete[] wave;
}

const FmInstrument &FmInstrumentView::getInstrument() const
{
    return bank.getInstrument(instrumentIndex);
}

const FmVoice &FmInstrumentView::getVoice() const
{
    return getInstrument().getVoice(voiceIndex);
}

BOOLEAN FmInstrumentView::isVoicePlayed() const
{
    return voiceIndex == 0 || getInstrument().isDoubleVoice();
}

BOOLEAN FmInstrumentView::isPercussion() const
{
    return instrumentIndex >= (int)bank.getProgramCount();
}

int FmInstrumentView::getPercussionKey() const
{
    return bank.getFirstPercussionKey() + instrumentIndex - (int)bank.getProgramCount();
}

void FmInstrumentView::setHovered(const FmInstrumentViewPart &part)
{
    hovered = part;
}

void FmInstrumentView::select(int inInstrument, const FmInstrumentPart &part)
{
    if (inInstrument < 0 || inInstrument >= (int)bank.getInstrumentCount())
    {
        return;
    }
    if (inInstrument != instrumentIndex)
    {
        instrumentIndex = inInstrument;
        voiceIndex = 0;
        monitor.stop();
        shownKey = isPercussion() ? getPercussionKey() : FIRST_KEY;
        revealing = TRUE;
    }
    selected = part;
    if (part.getVoice() != FmInstrumentPart::NONE)
    {
        setVoice(part.getVoice());
    }
}

void FmInstrumentView::setVoice(int index)
{
    if (index == voiceIndex)
    {
        return;
    }
    voiceIndex = index;
    // The envelopes of the other voice are not the ones of the note that plays
    monitor.stop();
}

int FmInstrumentView::getListStart() const
{
    return isPercussion() ? (int)bank.getProgramCount() : 0;
}

int FmInstrumentView::getListSize() const
{
    return isPercussion() ? (int)bank.getPercussionCount() : (int)bank.getProgramCount();
}

int FmInstrumentView::getVisibleRows() const
{
    return Math::max(1, (int)Math::floor(getListBox().getHeight() / ROW_HEIGHT));
}

void FmInstrumentView::setFirstRow(int row)
{
    firstRow = Math::max(0, Math::min(getListSize() - getVisibleRows(), row));
}

String FmInstrumentView::getInstrumentText(int index) const
{
    const int programs = (int)bank.getProgramCount();
    String text = String::valueOf(index < programs ? index : bank.getFirstPercussionKey() + index - programs);

    text += "  ";
    text += bank.getInstrument(index).getName();
    return text;
}

void FmInstrumentView::moveTypingOctave(int octaves)
{
    typingOctave = Math::max(FIRST_OCTAVE, Math::min(LAST_OCTAVE, typingOctave + octaves * KEYS_OF_OCTAVE));
}

BOOLEAN FmInstrumentView::hasSound(int key) const
{
    return key >= 0 && key < GeneralMidi::KEYS && (!isPercussion() || bank.hasPercussion(key));
}

BOOLEAN FmInstrumentView::isSounding(int key) const
{
    return sounding[key];
}

void FmInstrumentView::pressKey(int key)
{
    if (isPercussion() && bank.hasPercussion(key))
    {
        const int struck = (int)bank.getProgramCount() + key - bank.getFirstPercussionKey();
        if (struck != instrumentIndex)
        {
            select(struck, FmInstrumentPart::ofInstrument());
        }
    }
    sounding[key] = TRUE;
    shownKey = key;
    monitor.start(getInstrument(), voiceIndex, key);
}

void FmInstrumentView::releaseKey(int key)
{
    sounding[key] = FALSE;
    if (key == shownKey)
    {
        monitor.release();
    }
}

double FmInstrumentView::getPitch() const
{
    return FmSynthesizer::pitchOf(getInstrument(), voiceIndex, shownKey);
}

void FmInstrumentView::setWaveRate(long rate)
{
    waveRate = rate;
}

int FmInstrumentView::getFirstShownSample() const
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

void FmInstrumentView::reshape(double inWidth, double inHeight)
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

double FmInstrumentView::getMiddle() const
{
    return Math::floor(0.5 * height);
}

PianoRollBox FmInstrumentView::boxOf(double x, double y, double boxWidth, double boxHeight)
{
    return PianoRollBox(x, y, Math::max(0.0, boxWidth), Math::max(0.0, boxHeight));
}

double FmInstrumentView::getListWidth() const
{
    return width < NARROW_WIDTH ? NARROW_LIST_WIDTH : LIST_WIDTH;
}

PianoRollBox FmInstrumentView::getListBox() const
{
    return boxOf(0.0, BAR_HEIGHT, getListWidth() - SCROLL_SIZE, getMiddle() - BAR_HEIGHT);
}

PianoRollBox FmInstrumentView::getListScrollBox() const
{
    return boxOf(getListWidth() - SCROLL_SIZE, BAR_HEIGHT, SCROLL_SIZE, getMiddle() - BAR_HEIGHT);
}

PianoRollBox FmInstrumentView::getListThumbBox() const
{
    const PianoRollBox bar = getListScrollBox();
    const int rows = getVisibleRows();
    const int size = getListSize();
    if (rows >= size)
    {
        return bar;
    }
    const double thumb = Math::min(bar.getHeight(), Math::max(MINIMUM_THUMB, bar.getHeight() * rows / size));
    return boxOf(bar.getX(), bar.getY() + (bar.getHeight() - thumb) * firstRow / (size - rows), bar.getWidth(), thumb);
}

void FmInstrumentView::moveListThumb(double y)
{
    const PianoRollBox bar = getListScrollBox();
    const double way = bar.getHeight() - getListThumbBox().getHeight();
    if (way > 0.0)
    {
        setFirstRow((int)Math::round((y - bar.getY()) / way * (getListSize() - getVisibleRows())));
    }
}

PianoRollBox FmInstrumentView::getRowBox(int index) const
{
    const PianoRollBox list = getListBox();
    return PianoRollBox(list.getX(), list.getY() + (index - getListStart() - firstRow) * ROW_HEIGHT, list.getWidth(),
                        ROW_HEIGHT);
}

PianoRollBox FmInstrumentView::getButtonBox(FmInstrumentViewPartKind kind) const
{
    const double y = 0.5 * (BAR_HEIGHT - BUTTON_HEIGHT);
    switch (kind)
    {
    case FmInstrumentViewPartKind::PROGRAMS:
        return PianoRollBox(GAP, y, TAB_WIDTH, BUTTON_HEIGHT);
    case FmInstrumentViewPartKind::PERCUSSIONS:
        return PianoRollBox(GAP + TAB_WIDTH + 2.0, y, TAB_WIDTH, BUTTON_HEIGHT);
    case FmInstrumentViewPartKind::PREVIOUS:
        return PianoRollBox(3.0 * GAP + 2.0 * TAB_WIDTH, y, SMALL_BUTTON, BUTTON_HEIGHT);
    case FmInstrumentViewPartKind::NEXT:
        return PianoRollBox(3.0 * GAP + 2.0 * TAB_WIDTH + SMALL_BUTTON + 2.0, y, SMALL_BUTTON, BUTTON_HEIGHT);
    case FmInstrumentViewPartKind::OCTAVE_DOWN:
        return PianoRollBox(GAP, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
    case FmInstrumentViewPartKind::OCTAVE_UP:
        return PianoRollBox(GAP + SMALL_BUTTON + 2.0, getMiddle() + y, SMALL_BUTTON, BUTTON_HEIGHT);
    default:
        return PianoRollBox(0.0, 0.0, 0.0, 0.0);
    }
}

PianoRollBox FmInstrumentView::getVoiceButtonBox(int index) const
{
    return PianoRollBox(width - GAP - (2 - index) * (VOICE_WIDTH + 2.0), 0.5 * (BAR_HEIGHT - BUTTON_HEIGHT),
                        VOICE_WIDTH, BUTTON_HEIGHT);
}

PianoRollBox FmInstrumentView::getDiagramBox() const
{
    return boxOf(getListWidth(), BAR_HEIGHT, width - getListWidth(), getMiddle() - BAR_HEIGHT);
}

double FmInstrumentView::getArrowWidth() const
{
    return width < NARROW_WIDTH ? NARROW_ARROW_WIDTH : ARROW_WIDTH;
}

PianoRollBox FmInstrumentView::getColumnBox(FmInstrumentSection section) const
{
    const PianoRollBox area = getDiagramBox();
    const double column = Math::max(0.0, (area.getWidth() - 2.0 * getArrowWidth() - 4.0 * GAP) / 3.0);
    const int index = section == FmInstrumentSection::MODULATOR ? 0 : section == FmInstrumentSection::CARRIER ? 1 : 2;
    return boxOf(area.getX() + 2.0 * GAP + index * (column + getArrowWidth()), area.getY() + FEEDBACK_HEIGHT, column,
                 area.getHeight() - FEEDBACK_HEIGHT - BELOW_BOXES);
}

PianoRollBox FmInstrumentView::getFeedbackBox() const
{
    const PianoRollBox modulator = getColumnBox(FmInstrumentSection::MODULATOR);
    return boxOf(modulator.getX(), getDiagramBox().getY() + 4.0, modulator.getWidth() + getArrowWidth(),
                 FEEDBACK_HEIGHT - 8.0);
}

PianoRollBox FmInstrumentView::getWaveBox(FmInstrumentSection section) const
{
    const PianoRollBox column = getColumnBox(section);
    const double free = column.getHeight() - TITLE_HEIGHT - FmInstrumentPart::FIELDS * FIELD_HEIGHT - GAP;
    const double part = section == FmInstrumentSection::VOICE ? free : 0.5 * (free - GAP);
    return boxOf(column.getX() + GAP, column.getY() + TITLE_HEIGHT, column.getWidth() - 2.0 * GAP, part);
}

PianoRollBox FmInstrumentView::getEnvelopeBox(FmInstrumentSection section) const
{
    const PianoRollBox above = getWaveBox(section);
    return boxOf(above.getX(), above.getBottom() + GAP, above.getWidth(), above.getHeight());
}

PianoRollBox FmInstrumentView::getFieldBox(FmInstrumentSection section, int field) const
{
    const PianoRollBox column = getColumnBox(section);
    return PianoRollBox(column.getX() + 2.0,
                        column.getBottom() - 2.0 - (FmInstrumentPart::FIELDS - field) * FIELD_HEIGHT,
                        Math::max(0.0, column.getWidth() - 4.0), FIELD_HEIGHT);
}

PianoRollBox FmInstrumentView::getKeyOffsetBox() const
{
    return getFieldBox(FmInstrumentSection::VOICE, 1);
}

double FmInstrumentView::getPianoHeight() const
{
    return Math::min(MAXIMUM_PIANO_HEIGHT, PIANO_PART * (height - getMiddle() - BAR_HEIGHT));
}

PianoRollBox FmInstrumentView::getSoundBox() const
{
    const double top = getMiddle() + BAR_HEIGHT;
    return boxOf(0.0, top, width, height - top - getPianoHeight() - GAP);
}

PianoKeyboard FmInstrumentView::getKeyboard() const
{
    const double pianoHeight = Math::max(0.0, getPianoHeight());
    return PianoKeyboard(PianoRollBox(0.0, height - pianoHeight, width, pianoHeight),
                         isPercussion() ? FIRST_KEY : typingOctave + KEYS_OF_OCTAVE);
}

String FmInstrumentView::getTypingLetter(int key) const
{
    return PianoTypingKeys::getLetter(key - typingOctave);
}

FmInstrumentViewPart FmInstrumentView::findPart(double x, double y) const
{
    int i;

    for (i = 0; i < BUTTON_COUNT; i++)
    {
        if (getButtonBox(BUTTONS[i]).contains(x, y))
        {
            return FmInstrumentViewPart::of(BUTTONS[i], -1);
        }
    }
    for (i = 0; i < 2; i++)
    {
        if (getVoiceButtonBox(i).contains(x, y))
        {
            return FmInstrumentViewPart::of(FmInstrumentViewPartKind::VOICE, i);
        }
    }
    if (getListScrollBox().contains(x, y))
    {
        return FmInstrumentViewPart::of(FmInstrumentViewPartKind::LIST_SCROLL, -1);
    }
    if (getListBox().contains(x, y))
    {
        const int row = firstRow + (int)Math::floor((y - getListBox().getY()) / ROW_HEIGHT);
        return row < getListSize() && getRowBox(getListStart() + row).getBottom() <= getMiddle()
                   ? FmInstrumentViewPart::of(FmInstrumentViewPartKind::INSTRUMENT, getListStart() + row)
                   : FmInstrumentViewPart::of(FmInstrumentViewPartKind::NONE, -1);
    }
    if (getDiagramBox().contains(x, y))
    {
        return findElement(x, y);
    }
    if (getSoundBox().contains(x, y))
    {
        return FmInstrumentViewPart::of(FmInstrumentViewPartKind::WAVE, -1);
    }
    const int key = getKeyboard().findKey(x, y);
    return key >= 0 ? FmInstrumentViewPart::of(FmInstrumentViewPartKind::KEY, key)
                    : FmInstrumentViewPart::of(FmInstrumentViewPartKind::NONE, -1);
}

FmInstrumentViewPart FmInstrumentView::findElement(double x, double y) const
{
    FmInstrumentPart element = FmInstrumentPart::ofInstrument();
    if (getFeedbackBox().contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::FEEDBACK, voiceIndex, FmInstrumentPart::NONE);
    }
    else if (getKeyOffsetBox().contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::KEY_OFFSET, voiceIndex, FmInstrumentPart::NONE);
    }
    else if (getColumnBox(FmInstrumentSection::VOICE).contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::VOICE, voiceIndex, FmInstrumentPart::NONE);
    }
    else if (getColumnBox(FmInstrumentSection::MODULATOR).contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::MODULATOR, voiceIndex,
                                   findField(FmInstrumentSection::MODULATOR, x, y));
    }
    else if (getColumnBox(FmInstrumentSection::CARRIER).contains(x, y))
    {
        element =
            FmInstrumentPart(FmInstrumentSection::CARRIER, voiceIndex, findField(FmInstrumentSection::CARRIER, x, y));
    }
    return FmInstrumentViewPart(element.getSection() == FmInstrumentSection::INSTRUMENT
                                    ? FmInstrumentViewPartKind::NONE
                                    : FmInstrumentViewPartKind::DIAGRAM,
                                -1, element);
}

int FmInstrumentView::findField(FmInstrumentSection section, double x, double y) const
{
    int i;

    for (i = 0; i < FmInstrumentPart::FIELDS; i++)
    {
        if (getFieldBox(section, i).contains(x, y))
        {
            return i;
        }
    }
    return FmInstrumentPart::NONE;
}

String FmInstrumentView::getFieldTitle(int field)
{
    return FIELD_TITLES[field];
}

int FmInstrumentView::registerOf(FmInstrumentSection section, int field) const
{
    const FmOperator &source =
        section == FmInstrumentSection::MODULATOR ? getVoice().getModulator() : getVoice().getCarrier();
    switch (field)
    {
    case FmInstrumentPart::TREMOLO_VIBRATO:
        return OplRegisters::flagsOf(source);
    case FmInstrumentPart::ATTACK_DECAY:
        return OplRegisters::attackAndDecayOf(source);
    case FmInstrumentPart::SUSTAIN_RELEASE:
        return OplRegisters::sustainAndReleaseOf(source);
    case FmInstrumentPart::WAVEFORM:
        return OplRegisters::waveformOf(source);
    default:
        return OplRegisters::levelsOf(source);
    }
}

String FmInstrumentView::getFieldText(FmInstrumentSection section, int field) const
{
    const int value = registerOf(section, field);
    switch (field)
    {
    case FmInstrumentPart::TREMOLO_VIBRATO:
        return OplRegisterText::describeFlags(value);
    case FmInstrumentPart::ATTACK_DECAY:
        return OplRegisterText::describeAttackAndDecay(value);
    case FmInstrumentPart::SUSTAIN_RELEASE:
        return OplRegisterText::describeSustainAndRelease(value);
    case FmInstrumentPart::WAVEFORM:
        return OplRegisterText::describeWaveform(value);
    case FmInstrumentPart::SCALE:
        return OplRegisterText::describeScaling(value);
    default:
        return OplRegisterText::describeLevel(value);
    }
}

String FmInstrumentView::getSoundText(int line) const
{
    const FmInstrument &shown = getInstrument();
    const double pitch = getPitch();
    String text;

    switch (line)
    {
    case 0:
        text = GeneralMidi::getNoteName(shownKey);
        text += " sounds ";
        text += GeneralMidi::getNoteName((int)Math::round(pitch));
        text += ", ";
        text += String::valueOf(Math::round(FmSynthesizer::frequencyOf(pitch)));
        text += " Hz";
        break;
    case 1:
        text = getVoice().getKeyOffset() < 0 ? "Key " : "Key +";
        text += String::valueOf(getVoice().getKeyOffset());
        text += " semitones";
        break;
    case 2:
        if (shown.hasFixedKey())
        {
            text = "Every key plays ";
            text += GeneralMidi::getNoteName(shown.getFixedKey());
        }
        break;
    case 3:
        if (shown.isDoubleVoice())
        {
            // As Java, which rounds the halves up
            text = "Voice 2 at ";
            text += String::valueOf((long)Math::floor(100.0 * shown.getDetune() + 0.5));
            text += " cents";
        }
        else if (voiceIndex != 0)
        {
            text = "This voice is not played";
        }
        break;
    default:
        break;
    }
    return text;
}

String FmInstrumentView::describe() const
{
    String text;

    switch (hovered.getKind())
    {
    case FmInstrumentViewPartKind::INSTRUMENT:
        return getInstrumentText(hovered.getIndex());
    case FmInstrumentViewPartKind::KEY:
        return describeKey(hovered.getIndex());
    case FmInstrumentViewPartKind::WAVE:
        text = "The wave that is heard, ";
        text += String::valueOf(Math::round(1000.0 * SHOWN_SAMPLES / waveRate));
        text += " ms of it";
        return text;
    case FmInstrumentViewPartKind::DIAGRAM:
        return describeElement(hovered.getElement());
    default:
        return isPercussion() ? "Each key of the piano plays an instrument of the percussion"
                              : "Play with the pointer, or with the keys Z to M and Q to P; the arrows change octave "
                                "and instrument";
    }
}

String FmInstrumentView::describeKey(int key) const
{
    String text;

    if (!isPercussion())
    {
        text = GeneralMidi::getNoteName(key);
        text += ", key ";
        text += String::valueOf(key);
        return text;
    }
    if (bank.hasPercussion(key))
    {
        return getInstrumentText((int)bank.getProgramCount() + key - bank.getFirstPercussionKey());
    }
    text = "key ";
    text += String::valueOf(key);
    text += ", without an instrument";
    return text;
}

String FmInstrumentView::describeElement(const FmInstrumentPart &element) const
{
    const int connection = OplRegisters::connectionOf(getVoice());
    String text;

    switch (element.getSection())
    {
    case FmInstrumentSection::FEEDBACK:
        return OplRegisterText::withByte(connection, OplRegisterText::describeConnection(connection));
    case FmInstrumentSection::KEY_OFFSET:
        return "The semitones from the key of the note to the one that sounds";
    case FmInstrumentSection::VOICE:
        return getVoice().isAdditive() ? "The sum of both operators"
                                       : "The carrier, with its phase moved by the modulator";
    default:
        break;
    }
    text = element.getSection() == FmInstrumentSection::MODULATOR ? "Modulator" : "Carrier";
    if (element.getField() == FmInstrumentPart::NONE)
    {
        text += ": its wave, and its envelope with the key pressed for a second";
        return text;
    }
    text += ", ";
    text += getFieldTitle(element.getField()).toLowerCase();
    text += " ";
    text += OplRegisterText::withByte(registerOf(element.getSection(), element.getField()),
                                      getFieldText(element.getSection(), element.getField()));
    return text;
}
