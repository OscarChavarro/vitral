#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.h"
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

static const int VOICES = 2;
/// The pixels between the boxes of the diagram, for the arrows
static const double ARROW_WIDTH = 46.0;
static const double NARROW_ARROW_WIDTH = 22.0;
/// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
static const double FEEDBACK_HEIGHT = 26.0;
static const double BELOW_BOXES = 18.0;
/// BORROW: string constant; never deleted.
static const char *const FIELD_TITLES[] = {"Flags",    "Attack, decay", "Sustain, release",
                                           "Waveform", "Scaling",       "Level"};

const double FmInstrumentView::PRESSED_SECONDS = 1.0;
const double FmInstrumentView::RELEASED_SECONDS = 0.6;

FmInstrumentView::FmInstrumentView(const FmInstrumentBank &inBank, const String &inTitle)
    : InstrumentView(inTitle), bank(inBank), tab(0), selected(FmInstrumentPart::ofInstrument()), monitor()
{
}

int FmInstrumentView::getProgramCount() const
{
    return (int)bank.getProgramCount();
}

int FmInstrumentView::getPercussionCount() const
{
    return (int)bank.getPercussionCount();
}

int FmInstrumentView::getFirstPercussionKey() const
{
    return bank.getFirstPercussionKey();
}

BOOLEAN FmInstrumentView::hasPercussion(int key) const
{
    return bank.hasPercussion(key);
}

String FmInstrumentView::getInstrumentName(int index) const
{
    return bank.getInstrument(index).getName();
}

const FmInstrument &FmInstrumentView::getInstrument() const
{
    return bank.getInstrument(getInstrumentIndex());
}

void FmInstrumentView::select(int instrument, const FmInstrumentPart &part)
{
    selectElement(instrument, part.getNumber());
}

void FmInstrumentView::showInstrument()
{
    tab = 0;
    monitor.stop();
}

void FmInstrumentView::showElement(int element)
{
    selected = FmInstrumentPart::ofNumber(element);
    if (selected.getVoice() != FmInstrumentPart::NONE)
    {
        setTab(selected.getVoice());
    }
}

int FmInstrumentView::getTabCount() const
{
    return VOICES;
}

String FmInstrumentView::getTabText(int index) const
{
    String text("Voice ");

    text += String::valueOf(index + 1);
    return text;
}

int FmInstrumentView::getTab() const
{
    return tab;
}

void FmInstrumentView::setTab(int inTab)
{
    if (inTab == tab)
    {
        return;
    }
    tab = inTab;
    // The envelopes of the other voice are not the ones of the note that plays
    monitor.stop();
}

BOOLEAN FmInstrumentView::isTabPlayed(int index) const
{
    return index == 0 || getInstrument().isDoubleVoice();
}

const FmVoice &FmInstrumentView::getVoice() const
{
    return getInstrument().getVoice(tab);
}

BOOLEAN FmInstrumentView::isVoicePlayed() const
{
    return isTabPlayed(tab);
}

void FmInstrumentView::startMonitor(int key)
{
    monitor.start(getInstrument(), tab, key);
}

void FmInstrumentView::releaseMonitor()
{
    monitor.release();
}

void FmInstrumentView::advanceMonitor(double seconds)
{
    monitor.advance(seconds);
}

BOOLEAN FmInstrumentView::isMonitorActive() const
{
    return monitor.isActive();
}

double FmInstrumentView::getPitch() const
{
    return FmSynthesizer::pitchOf(getInstrument(), tab, getShownKey());
}

double FmInstrumentView::getArrowWidth() const
{
    return isNarrow() ? NARROW_ARROW_WIDTH : ARROW_WIDTH;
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

int FmInstrumentView::findElement(double x, double y) const
{
    FmInstrumentPart element = FmInstrumentPart::ofInstrument();
    if (getFeedbackBox().contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::FEEDBACK, tab, FmInstrumentPart::NONE);
    }
    else if (getKeyOffsetBox().contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::KEY_OFFSET, tab, FmInstrumentPart::NONE);
    }
    else if (getColumnBox(FmInstrumentSection::VOICE).contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::VOICE, tab, FmInstrumentPart::NONE);
    }
    else if (getColumnBox(FmInstrumentSection::MODULATOR).contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::MODULATOR, tab,
                                   findField(FmInstrumentSection::MODULATOR, x, y));
    }
    else if (getColumnBox(FmInstrumentSection::CARRIER).contains(x, y))
    {
        element =
            FmInstrumentPart(FmInstrumentSection::CARRIER, tab, findField(FmInstrumentSection::CARRIER, x, y));
    }
    return element.getNumber();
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
        text = GeneralMidi::getNoteName(getShownKey());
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
        else if (tab != 0)
        {
            text = "This voice is not played";
        }
        break;
    default:
        break;
    }
    return text;
}

String FmInstrumentView::describeElement(int number) const
{
    const FmInstrumentPart element = FmInstrumentPart::ofNumber(number);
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
