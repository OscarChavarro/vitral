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

namespace
{

constexpr double BUTTON_HEIGHT = 24.0;
constexpr double SMALL_BUTTON = 24.0;
constexpr double TAB_WIDTH = 84.0;
constexpr double VOICE_WIDTH = 62.0;
constexpr double LIST_WIDTH = 200.0;
constexpr double NARROW_LIST_WIDTH = 130.0;
constexpr double NARROW_WIDTH = 640.0;
/// The pixels between the boxes of the diagram, for the arrows
constexpr double ARROW_WIDTH = 46.0;
constexpr double NARROW_ARROW_WIDTH = 22.0;
/// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
constexpr double FEEDBACK_HEIGHT = 26.0;
constexpr double BELOW_BOXES = 18.0;
constexpr double MAXIMUM_PIANO_HEIGHT = 130.0;
constexpr double PIANO_PART = 0.42;
constexpr double MINIMUM_THUMB = 24.0;
constexpr int KEYS_OF_OCTAVE = 12;
constexpr int FIRST_OCTAVE = 24;
constexpr int LAST_OCTAVE = 84;
constexpr int FIRST_TYPING_OCTAVE = 48;
constexpr int BUTTON_COUNT = 6;
const FmInstrumentViewPartKind BUTTONS[BUTTON_COUNT] = {
    FmInstrumentViewPartKind::PROGRAMS, FmInstrumentViewPartKind::PERCUSSIONS, FmInstrumentViewPartKind::PREVIOUS,
    FmInstrumentViewPartKind::NEXT,     FmInstrumentViewPartKind::OCTAVE_DOWN, FmInstrumentViewPartKind::OCTAVE_UP};
const char *const FIELD_TITLES[] = {"Flags", "Attack, decay", "Sustain, release", "Waveform", "Scaling", "Level"};

} // namespace

constexpr double FmInstrumentView::BAR_HEIGHT;
constexpr double FmInstrumentView::ROW_HEIGHT;
constexpr double FmInstrumentView::SCROLL_SIZE;
constexpr double FmInstrumentView::GAP;
constexpr double FmInstrumentView::TITLE_HEIGHT;
constexpr double FmInstrumentView::FIELD_HEIGHT;
constexpr double FmInstrumentView::PRESSED_SECONDS;
constexpr double FmInstrumentView::RELEASED_SECONDS;
constexpr int FmInstrumentView::WAVE_SAMPLES;
constexpr int FmInstrumentView::SHOWN_SAMPLES;
constexpr int FmInstrumentView::FIRST_KEY;

FmInstrumentView::FmInstrumentView(const FmInstrumentBank &inBank, const java::String &inTitle)
    : bank(inBank), title(inTitle), width(0.0), height(0.0), instrumentIndex(0), voiceIndex(0),
      selected(FmInstrumentPart::ofInstrument()), hovered(FmInstrumentViewPart::of(FmInstrumentViewPartKind::NONE, -1)),
      firstRow(0), revealing(true), typingOctave(FIRST_TYPING_OCTAVE), shownKey(FIRST_KEY), monitor(), waveRate(44100)
{
    for (int i = 0; i < GeneralMidi::KEYS; i++)
    {
        sounding[i] = false;
    }
    for (int i = 0; i < WAVE_SAMPLES; i++)
    {
        wave[i] = 0.0;
    }
}

const FmInstrument &FmInstrumentView::getInstrument() const
{
    return bank.getInstrument(instrumentIndex);
}

const FmVoice &FmInstrumentView::getVoice() const
{
    return getInstrument().getVoice(voiceIndex);
}

bool FmInstrumentView::isVoicePlayed() const
{
    return voiceIndex == 0 || getInstrument().isDoubleVoice();
}

bool FmInstrumentView::isPercussion() const
{
    return instrumentIndex >= bank.getProgramCount();
}

int FmInstrumentView::getPercussionKey() const
{
    return bank.getFirstPercussionKey() + instrumentIndex - bank.getProgramCount();
}

void FmInstrumentView::setHovered(const FmInstrumentViewPart &part)
{
    hovered = part;
}

void FmInstrumentView::select(int inInstrument, const FmInstrumentPart &part)
{
    if (inInstrument < 0 || inInstrument >= bank.getInstrumentCount())
    {
        return;
    }
    if (inInstrument != instrumentIndex)
    {
        instrumentIndex = inInstrument;
        voiceIndex = 0;
        monitor.stop();
        shownKey = isPercussion() ? getPercussionKey() : FIRST_KEY;
        revealing = true;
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
    return isPercussion() ? bank.getProgramCount() : 0;
}

int FmInstrumentView::getListSize() const
{
    return isPercussion() ? bank.getPercussionCount() : bank.getProgramCount();
}

int FmInstrumentView::getVisibleRows() const
{
    return java::Math::max(1, static_cast<int>(java::Math::floor(getListBox().getHeight() / ROW_HEIGHT)));
}

void FmInstrumentView::setFirstRow(int row)
{
    firstRow = java::Math::max(0, java::Math::min(getListSize() - getVisibleRows(), row));
}

java::String FmInstrumentView::getInstrumentText(int index) const
{
    const int programs = bank.getProgramCount();
    const int number = index < programs ? index : bank.getFirstPercussionKey() + index - programs;
    return java::String::valueOf(number) + "  " + bank.getInstrument(index).getName();
}

void FmInstrumentView::moveTypingOctave(int octaves)
{
    typingOctave = java::Math::max(FIRST_OCTAVE, java::Math::min(LAST_OCTAVE, typingOctave + octaves * KEYS_OF_OCTAVE));
}

bool FmInstrumentView::hasSound(int key) const
{
    return key >= 0 && key < GeneralMidi::KEYS && (!isPercussion() || bank.hasPercussion(key));
}

bool FmInstrumentView::isSounding(int key) const
{
    return sounding[key];
}

void FmInstrumentView::pressKey(int key)
{
    if (isPercussion() && bank.hasPercussion(key))
    {
        const int struck = bank.getProgramCount() + key - bank.getFirstPercussionKey();
        if (struck != instrumentIndex)
        {
            select(struck, FmInstrumentPart::ofInstrument());
        }
    }
    sounding[key] = true;
    shownKey = key;
    monitor.start(getInstrument(), voiceIndex, key);
}

void FmInstrumentView::releaseKey(int key)
{
    sounding[key] = false;
    if (key == shownKey)
    {
        monitor.release();
    }
}

double FmInstrumentView::getPitch() const
{
    return FmSynthesizer::pitchOf(getInstrument(), voiceIndex, shownKey);
}

void FmInstrumentView::setWaveRate(int rate)
{
    waveRate = rate;
}

int FmInstrumentView::getFirstShownSample() const
{
    const int last = WAVE_SAMPLES - SHOWN_SAMPLES;
    double highest = 0.0;
    for (int i = 0; i < WAVE_SAMPLES; i++)
    {
        highest = java::Math::max(highest, wave[i]);
    }
    int found = last;
    bool under = false;
    bool atTheTop = false;
    int crossing = last;
    // The last crossing before a sample near the maximum, which a wave with many crossings has once in its period
    for (int i = 1; i <= last; i++)
    {
        if (wave[i - 1] <= 0.0 && wave[i] > 0.0)
        {
            crossing = i;
            under = true;
        }
        atTheTop = wave[i] > 0.9 * highest;
        if (under && atTheTop)
        {
            found = crossing;
            under = false;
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
        revealing = false;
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
    return java::Math::floor(0.5 * height);
}

PianoRollBox FmInstrumentView::boxOf(double x, double y, double boxWidth, double boxHeight)
{
    return PianoRollBox(x, y, java::Math::max(0.0, boxWidth), java::Math::max(0.0, boxHeight));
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
    const double thumb =
        java::Math::min(bar.getHeight(), java::Math::max(MINIMUM_THUMB, bar.getHeight() * rows / size));
    return boxOf(bar.getX(), bar.getY() + (bar.getHeight() - thumb) * firstRow / (size - rows), bar.getWidth(), thumb);
}

void FmInstrumentView::moveListThumb(double y)
{
    const PianoRollBox bar = getListScrollBox();
    const double way = bar.getHeight() - getListThumbBox().getHeight();
    if (way > 0.0)
    {
        setFirstRow(static_cast<int>(java::Math::round((y - bar.getY()) / way * (getListSize() - getVisibleRows()))));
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
    const double column = java::Math::max(0.0, (area.getWidth() - 2.0 * getArrowWidth() - 4.0 * GAP) / 3.0);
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
                        java::Math::max(0.0, column.getWidth() - 4.0), FIELD_HEIGHT);
}

PianoRollBox FmInstrumentView::getKeyOffsetBox() const
{
    return getFieldBox(FmInstrumentSection::VOICE, 1);
}

double FmInstrumentView::getPianoHeight() const
{
    return java::Math::min(MAXIMUM_PIANO_HEIGHT, PIANO_PART * (height - getMiddle() - BAR_HEIGHT));
}

PianoRollBox FmInstrumentView::getSoundBox() const
{
    const double top = getMiddle() + BAR_HEIGHT;
    return boxOf(0.0, top, width, height - top - getPianoHeight() - GAP);
}

PianoKeyboard FmInstrumentView::getKeyboard() const
{
    const double pianoHeight = java::Math::max(0.0, getPianoHeight());
    return PianoKeyboard(PianoRollBox(0.0, height - pianoHeight, width, pianoHeight),
                         isPercussion() ? FIRST_KEY : typingOctave + KEYS_OF_OCTAVE);
}

java::String FmInstrumentView::getTypingLetter(int key) const
{
    return PianoTypingKeys::getLetter(key - typingOctave);
}

FmInstrumentViewPart FmInstrumentView::findPart(double x, double y) const
{
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        if (getButtonBox(BUTTONS[i]).contains(x, y))
        {
            return FmInstrumentViewPart::of(BUTTONS[i], -1);
        }
    }
    for (int i = 0; i < 2; i++)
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
        const int row = firstRow + static_cast<int>(java::Math::floor((y - getListBox().getY()) / ROW_HEIGHT));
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
    for (int i = 0; i < FmInstrumentPart::FIELDS; i++)
    {
        if (getFieldBox(section, i).contains(x, y))
        {
            return i;
        }
    }
    return FmInstrumentPart::NONE;
}

java::String FmInstrumentView::getFieldTitle(int field)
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

java::String FmInstrumentView::getFieldText(FmInstrumentSection section, int field) const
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

java::String FmInstrumentView::getSoundText(int line) const
{
    const FmInstrument &shown = getInstrument();
    const double pitch = getPitch();
    switch (line)
    {
    case 0:
        return GeneralMidi::getNoteName(shownKey) + " sounds " +
               GeneralMidi::getNoteName(static_cast<int>(java::Math::round(pitch))) + ", " +
               java::String::valueOf(java::Math::round(FmSynthesizer::frequencyOf(pitch))) + " Hz";
    case 1:
        return java::String("Key ") + (getVoice().getKeyOffset() < 0 ? "" : "+") +
               java::String::valueOf(getVoice().getKeyOffset()) + " semitones";
    case 2:
        return shown.hasFixedKey() ? "Every key plays " + GeneralMidi::getNoteName(shown.getFixedKey())
                                   : java::String("");
    case 3:
        if (!shown.isDoubleVoice())
        {
            return voiceIndex == 0 ? "" : "This voice is not played";
        }
        // As Java, which rounds the halves up
        return java::String("Voice 2 at ") +
               java::String::valueOf(static_cast<long>(java::Math::floor(100.0 * shown.getDetune() + 0.5))) + " cents";
    default:
        return "";
    }
}

java::String FmInstrumentView::describe() const
{
    switch (hovered.getKind())
    {
    case FmInstrumentViewPartKind::INSTRUMENT:
        return getInstrumentText(hovered.getIndex());
    case FmInstrumentViewPartKind::KEY:
        return describeKey(hovered.getIndex());
    case FmInstrumentViewPartKind::WAVE:
        return java::String("The wave that is heard, ") +
               java::String::valueOf(java::Math::round(1000.0 * SHOWN_SAMPLES / waveRate)) + " ms of it";
    case FmInstrumentViewPartKind::DIAGRAM:
        return describeElement(hovered.getElement());
    default:
        return isPercussion() ? "Each key of the piano plays an instrument of the percussion"
                              : "Play with the pointer, or with the keys Z to M and Q to P; the arrows change octave "
                                "and instrument";
    }
}

java::String FmInstrumentView::describeKey(int key) const
{
    if (!isPercussion())
    {
        return GeneralMidi::getNoteName(key) + ", key " + java::String::valueOf(key);
    }
    return bank.hasPercussion(key) ? getInstrumentText(bank.getProgramCount() + key - bank.getFirstPercussionKey())
                                   : java::String("key ") + java::String::valueOf(key) + ", without an instrument";
}

java::String FmInstrumentView::describeElement(const FmInstrumentPart &element) const
{
    const int connection = OplRegisters::connectionOf(getVoice());
    java::String text;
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
        text = element.getSection() == FmInstrumentSection::MODULATOR ? "Modulator" : "Carrier";
        if (element.getField() == FmInstrumentPart::NONE)
        {
            return text + ": its wave, and its envelope with the key pressed for a second";
        }
        return text + ", " + getFieldTitle(element.getField()).toLowerCase() + " " +
               OplRegisterText::withByte(registerOf(element.getSection(), element.getField()),
                                         getFieldText(element.getSection(), element.getField()));
    }
}
