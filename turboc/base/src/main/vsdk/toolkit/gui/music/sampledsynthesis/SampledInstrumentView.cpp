#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/sampledsynthesis/SampledInstrumentView.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegionText.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"

static const double REGIONS_HEIGHT = 24.0;
/// The keys at the sides of the place of the regions
static const double LOWEST_KEY = 12.0;
static const double HIGHEST_KEY = 120.0;
static const double SMALLEST_REGION = 6.0;
/// BORROW: string constant; never deleted.
static const char *const COLUMN_TITLES[SampledInstrumentView::COLUMNS] = {"Recording", "Along the note",
                                                                         "Sound of the key"};
/// BORROW: string constant; never deleted.
static const char *const LINE_TITLES[SampledInstrumentView::COLUMNS][SampledInstrumentView::LINES] = {
    {"Recorded", "Samples", "Rate", "Loop", "Loop pitch"},
    {"Attack", "Held", "Release", "Tremolo", "Vibrato"},
    {"Key", "Speed", "Keys", "Scale", "Balance"}};
static const SampledInstrumentSection LINE_SECTIONS[SampledInstrumentView::COLUMNS][SampledInstrumentView::LINES] = {
    {SampledInstrumentSection::ROOT, SampledInstrumentSection::SAMPLES, SampledInstrumentSection::RATE,
     SampledInstrumentSection::LOOP, SampledInstrumentSection::LOOP},
    {SampledInstrumentSection::ENVELOPE, SampledInstrumentSection::ENVELOPE, SampledInstrumentSection::ENVELOPE,
     SampledInstrumentSection::TREMOLO, SampledInstrumentSection::VIBRATO},
    {SampledInstrumentSection::REGION, SampledInstrumentSection::REGION, SampledInstrumentSection::KEYS,
     SampledInstrumentSection::SCALE, SampledInstrumentSection::BALANCE}};

const double SampledInstrumentView::PRESSED_SECONDS = 1.5;
const double SampledInstrumentView::RELEASED_SECONDS = 1.0;
const double SampledInstrumentView::OSCILLATION_SECONDS = 2.0;
const double SampledInstrumentView::START_SECONDS = 0.02;
const double SampledInstrumentView::HEARD_SECONDS = 0.02;

SampledInstrumentView::SampledInstrumentView(const SampledInstrumentMap &map, const String &inExtension,
                                             const String &inTitle)
    : InstrumentView(inTitle), bank(map), extension(inExtension), firstPercussionKey(0), percussionCount(0),
      regionIndex(0), selected(SampledInstrumentPart::ofInstrument()), monitor()
{
    int key;

    for (key = GeneralMidi::KEYS - 1; key >= 0; key--)
    {
        if (!map.getPercussionFile(key).isEmpty())
        {
            percussionCount = percussionCount == 0 ? 1 : firstPercussionKey - key + percussionCount;
            firstPercussionKey = key;
        }
    }
}

const String &SampledInstrumentView::getFile(int index) const
{
    return index < GeneralMidi::PROGRAMS
               ? bank.getMap().getProgramFile(index)
               : bank.getMap().getPercussionFile(firstPercussionKey + index - GeneralMidi::PROGRAMS);
}

int SampledInstrumentView::findInstrument(const String &file) const
{
    int i;

    for (i = 0; i < getInstrumentCount(); i++)
    {
        if (!file.isEmpty() && getFile(i).equalsIgnoreCase(file))
        {
            return i;
        }
    }
    return -1;
}

ArrayList<String> SampledInstrumentView::getMissingFiles() const
{
    int i;

    ArrayList<String> files;
    addMissing(files, getFile(getInstrumentIndex()));
    for (i = 0; isPercussion() && i < percussionCount; i++)
    {
        addMissing(files, getFile(GeneralMidi::PROGRAMS + i));
    }
    return files;
}

BOOLEAN SampledInstrumentView::hasFile(const ArrayList<String> &files, const String &file)
{
    int i;

    for (i = 0; i < files.size(); i++)
    {
        if (files.get(i).equals(file))
        {
            return TRUE;
        }
    }
    return FALSE;
}

void SampledInstrumentView::addMissing(ArrayList<String> &files, const String &file) const
{
    if (!file.isEmpty() && !bank.hasFile(file) && !hasFile(refusedFiles, file) && !hasFile(files, file))
    {
        files.add(file);
    }
}

void SampledInstrumentView::addInstrument(const String &file, SampledInstrument *instrument)
{
    if (bank.hasFile(file))
    {
        delete instrument;
        return;
    }
    bank.addInstrument(file, instrument);
    if (getInstrument() == instrument)
    {
        regionIndex = instrument->getRegionIndexOfKey(getShownKey());
    }
}

void SampledInstrumentView::refuseFile(const String &file)
{
    refusedFiles.add(file);
}

int SampledInstrumentView::getProgramCount() const
{
    return GeneralMidi::PROGRAMS;
}

int SampledInstrumentView::getPercussionCount() const
{
    return percussionCount;
}

int SampledInstrumentView::getFirstPercussionKey() const
{
    return firstPercussionKey;
}

BOOLEAN SampledInstrumentView::hasPercussion(int key) const
{
    return bank.getPercussion(key) != NULL;
}

String SampledInstrumentView::getInstrumentName(int index) const
{
    const String &file = getFile(index);

    if (file.isEmpty())
    {
        return "-";
    }
    const String name = index < GeneralMidi::PROGRAMS
                            ? GeneralMidi::getProgramName(index)
                            : GeneralMidi::getPercussionName(firstPercussionKey + index - GeneralMidi::PROGRAMS);
    return name.isEmpty() ? file : name;
}

String SampledInstrumentView::getInstrumentTitle() const
{
    const String &file = getFile(getInstrumentIndex());
    /// BORROW: result of `SampledInstrumentView::getInstrument`; valid in this function; never
    /// deleted here.
    const SampledInstrument *shownRef = getInstrument();
    String text = InstrumentView::getInstrumentTitle();

    if (!file.isEmpty())
    {
        text += ": ";
        text += file;
        text += extension;
    }
    if (shownRef != NULL)
    {
        text += ", ";
        text += String::valueOf(shownRef->getRegionCount());
        text += shownRef->getRegionCount() == 1 ? " sound" : " sounds";
    }
    return text;
}

const SampledInstrument *SampledInstrumentView::getInstrument() const
{
    return isPercussion() ? bank.getPercussion(getPercussionKey()) : bank.getProgram(getInstrumentIndex());
}

String SampledInstrumentView::getMissingText() const
{
    const String &file = getFile(getInstrumentIndex());

    if (file.isEmpty())
    {
        return "No file plays this instrument";
    }
    const BOOLEAN refused = hasFile(refusedFiles, file);
    String text(refused ? "" : "Reading ");
    text += file;
    text += extension;
    text += refused ? " could not be read" : "...";
    return text;
}

BOOLEAN SampledInstrumentView::hasSound(int key) const
{
    return InstrumentView::hasSound(key) && (isPercussion() || getInstrument() != NULL);
}

void SampledInstrumentView::showInstrument()
{
    monitor.stop();
    /// BORROW: result of `SampledInstrumentView::getInstrument`; valid in this function; never
    /// deleted here.
    const SampledInstrument *shownRef = getInstrument();
    regionIndex = shownRef == NULL ? 0 : shownRef->getRegionIndexOfKey(getShownKey());
}

void SampledInstrumentView::select(int instrument, const SampledInstrumentPart &part)
{
    selectElement(instrument, part.getNumber());
}

void SampledInstrumentView::showElement(int element)
{
    selected = SampledInstrumentPart::ofNumber(element);
    /// BORROW: result of `SampledInstrumentView::getInstrument`; valid in this function; never
    /// deleted here.
    const SampledInstrument *shownRef = getInstrument();
    const int region = selected.getRegion();
    if (shownRef == NULL || region < 0 || region >= (int)shownRef->getRegionCount() || region == regionIndex)
    {
        return;
    }
    regionIndex = region;
    monitor.stop();
    if (!isPercussion() && shownRef->getRegionIndexOfKey(getShownKey()) != region)
    {
        const SampledRegion &chosen = shownRef->getRegion(region);
        // As Java, which rounds the halves up
        const double root = Math::floor(chosen.getRootPitch() + 0.5);
        const double pitch = Math::max(Math::ceil(chosen.getLowPitch()),
                                             Math::min(Math::floor(chosen.getHighPitch()), root));
        setShownKey((int)Math::max(0.0, Math::min(GeneralMidi::KEYS - 1.0, pitch)));
    }
}

const SampledRegion *SampledInstrumentView::getRegion() const
{
    /// BORROW: result of `SampledInstrumentView::getInstrument`; valid in this function; never
    /// deleted here.
    const SampledInstrument *shownRef = getInstrument();
    return shownRef == NULL ? NULL : &shownRef->getRegion(regionIndex);
}

int SampledInstrumentView::getTabCount() const
{
    return 0;
}

String SampledInstrumentView::getTabText(int /*tab*/) const
{
    return "";
}

int SampledInstrumentView::getTab() const
{
    return 0;
}

void SampledInstrumentView::setTab(int /*tab*/)
{
}

BOOLEAN SampledInstrumentView::isTabPlayed(int /*tab*/) const
{
    return TRUE;
}

void SampledInstrumentView::startMonitor(int key)
{
    /// BORROW: result of `SampledInstrumentView::getInstrument`; valid in this function; never
    /// deleted here.
    const SampledInstrument *shownRef = getInstrument();
    if (shownRef == NULL)
    {
        return;
    }
    const int played = shownRef->getRegionIndexOfKey(key);
    if (played != regionIndex)
    {
        regionIndex = played;
        selected = SampledInstrumentPart::ofInstrument();
    }
    monitor.start(*getRegion(), key, isPercussion());
}

void SampledInstrumentView::releaseMonitor()
{
    monitor.release();
}

void SampledInstrumentView::advanceMonitor(double seconds)
{
    monitor.advance(seconds);
}

BOOLEAN SampledInstrumentView::isMonitorActive() const
{
    return monitor.isActive();
}

PianoRollBox SampledInstrumentView::getRegionsBox() const
{
    const PianoRollBox area = getDiagramBox();
    return boxOf(area.getX() + 2.0 * GAP, area.getY() + GAP, area.getWidth() - 4.0 * GAP, REGIONS_HEIGHT);
}

double SampledInstrumentView::getPitchX(double pitch) const
{
    const PianoRollBox box = getRegionsBox();
    const double place = (pitch - LOWEST_KEY) / (HIGHEST_KEY - LOWEST_KEY);
    return box.getX() + box.getWidth() * Math::max(0.0, Math::min(1.0, place));
}

PianoRollBox SampledInstrumentView::getRegionBox(int index) const
{
    const PianoRollBox box = getRegionsBox();
    const SampledRegion &region = getInstrument()->getRegion(index);
    const double right = Math::max(getPitchX(region.getHighPitch()), box.getX() + SMALLEST_REGION);
    const double left = Math::min(getPitchX(region.getLowPitch()), right - SMALLEST_REGION);
    return boxOf(left, box.getY(), right - left, box.getHeight());
}

PianoRollBox SampledInstrumentView::getColumnBox(int column) const
{
    const PianoRollBox area = getDiagramBox();
    const double top = getRegionsBox().getBottom() + GAP;
    const double columnWidth = Math::max(0.0, (area.getWidth() - (COLUMNS + 3.0) * GAP) / COLUMNS);
    return boxOf(area.getX() + 2.0 * GAP + column * (columnWidth + GAP), top, columnWidth,
                 area.getBottom() - top - GAP);
}

PianoRollBox SampledInstrumentView::getPlotsBox(int column) const
{
    const PianoRollBox box = getColumnBox(column);
    return boxOf(box.getX() + GAP, box.getY() + TITLE_HEIGHT, box.getWidth() - 2.0 * GAP,
                 box.getHeight() - TITLE_HEIGHT - LINES * FIELD_HEIGHT - GAP);
}

PianoRollBox SampledInstrumentView::getPlotBox(int column, int row) const
{
    const PianoRollBox plots = getPlotsBox(column);
    const double plotHeight = 0.5 * (plots.getHeight() - GAP);
    return boxOf(plots.getX(), plots.getY() + row * (plotHeight + GAP), plots.getWidth(), plotHeight);
}

PianoRollBox SampledInstrumentView::getSamplesBox() const
{
    return getPlotBox(RECORDING, 0);
}

PianoRollBox SampledInstrumentView::getLoopBox() const
{
    return getPlotBox(RECORDING, 1);
}

PianoRollBox SampledInstrumentView::getEnvelopeBox() const
{
    return getPlotBox(ENVELOPE, 0);
}

PianoRollBox SampledInstrumentView::getHalfBox(int half) const
{
    const PianoRollBox box = getPlotBox(ENVELOPE, 1);
    const double halfWidth = 0.5 * (box.getWidth() - GAP);
    return boxOf(box.getX() + half * (halfWidth + GAP), box.getY(), halfWidth, box.getHeight());
}

PianoRollBox SampledInstrumentView::getTremoloBox() const
{
    return getHalfBox(0);
}

PianoRollBox SampledInstrumentView::getVibratoBox() const
{
    return getHalfBox(1);
}

PianoRollBox SampledInstrumentView::getHeardBox() const
{
    return getPlotsBox(SOUND);
}

PianoRollBox SampledInstrumentView::getLineBox(int column, int line) const
{
    const PianoRollBox box = getColumnBox(column);
    return boxOf(box.getX() + 2.0, box.getBottom() - 2.0 - (LINES - line) * FIELD_HEIGHT, box.getWidth() - 4.0,
                 FIELD_HEIGHT);
}

int SampledInstrumentView::findElement(double x, double y) const
{
    int i;
    int column;

    /// BORROW: result of `SampledInstrumentView::getInstrument`; valid in this function; never
    /// deleted here.
    const SampledInstrument *shownRef = getInstrument();
    if (shownRef == NULL)
    {
        return WHOLE_INSTRUMENT;
    }
    for (i = 0; i < (int)shownRef->getRegionCount(); i++)
    {
        if (getRegionBox(i).contains(x, y))
        {
            return SampledInstrumentPart(SampledInstrumentSection::REGION, i).getNumber();
        }
    }
    for (column = 0; column < COLUMNS; column++)
    {
        if (getColumnBox(column).contains(x, y))
        {
            return SampledInstrumentPart(findSection(column, x, y), regionIndex).getNumber();
        }
    }
    return WHOLE_INSTRUMENT;
}

SampledInstrumentSection SampledInstrumentView::findSection(int column, double x, double y) const
{
    int line;

    for (line = 0; line < LINES; line++)
    {
        if (getLineBox(column, line).contains(x, y))
        {
            return LINE_SECTIONS[column][line];
        }
    }
    if (getSamplesBox().contains(x, y))
    {
        return SampledInstrumentSection::SAMPLES;
    }
    if (getLoopBox().contains(x, y))
    {
        return SampledInstrumentSection::LOOP;
    }
    if (getEnvelopeBox().contains(x, y))
    {
        return SampledInstrumentSection::ENVELOPE;
    }
    if (getTremoloBox().contains(x, y))
    {
        return SampledInstrumentSection::TREMOLO;
    }
    return getVibratoBox().contains(x, y) ? SampledInstrumentSection::VIBRATO : SampledInstrumentSection::REGION;
}

String SampledInstrumentView::getColumnTitle(int column)
{
    return COLUMN_TITLES[column];
}

String SampledInstrumentView::getLineTitle(int column, int line)
{
    return LINE_TITLES[column][line];
}

SampledInstrumentSection SampledInstrumentView::getLineSection(int column, int line)
{
    return LINE_SECTIONS[column][line];
}

String SampledInstrumentView::getLineText(int column, int line) const
{
    const SampledRegion &region = *getRegion();
    return column == RECORDING  ? getRecordingText(region, line)
           : column == ENVELOPE ? getEnvelopeText(region, line)
                                : getSoundText(region, line);
}

String SampledInstrumentView::getRecordingText(const SampledRegion &region, int line)
{
    const double rate = region.getSampleRate();
    const long frames = region.getSamples().size();
    String text;

    switch (line)
    {
    case 0:
        text = SampledRegionText::describePitch(region.getRootPitch());
        text += ", ";
        text += SampledRegionText::describeFrequency(region.getRootPitch());
        break;
    case 1:
        text = String::valueOf(frames);
        text += ", ";
        text += SampledRegionText::describeTime(frames / rate);
        break;
    case 2:
        text = String::valueOf(region.getSampleRate());
        text += " Hz";
        break;
    case 3:
        if (!region.hasLoop())
        {
            return "none: it is heard once";
        }
        text = SampledRegionText::describeNumber(region.getLoopStart(), 1);
        text += " to ";
        text += SampledRegionText::describeNumber(region.getLoopEnd(), 1);
        text += region.isLoopedBothWays() ? ", both ways" : "";
        break;
    default:
        if (!region.hasLoop())
        {
            return "-";
        }
        text = "each ";
        text += SampledRegionText::describeNumber(1000.0 * region.getLoopLength() / rate, 1);
        text += " ms";
        break;
    }
    return text;
}

String SampledInstrumentView::getEnvelopeText(const SampledRegion &region, int line) const
{
    const SampledEnvelope &envelope = region.getEnvelope();
    const double held = envelope.getLevel(SampledEnvelope::HELD_LEVEL);
    String text;

    switch (line)
    {
    case 0:
        text = SampledRegionText::describeLoss(envelope.getLevel(0));
        text += " in ";
        text += SampledRegionText::describeTime(timeTo(envelope, SampledEnvelope::SILENCE, 0, 0));
        break;
    case 1:
        if (!envelope.isHeld())
        {
            return "no, it goes on";
        }
        text = "at ";
        text += SampledRegionText::describeLoss(held);
        text += " from ";
        text += SampledRegionText::describeTime(
            timeTo(envelope, SampledEnvelope::SILENCE, 0, SampledEnvelope::HELD_LEVEL));
        break;
    case 2:
        if (!SampledVoiceMonitor::endsWithKey(region, isPercussion()))
        {
            return "not heard: it plays to its end";
        }
        text = "silence in ";
        text += SampledRegionText::describeTime(
            timeTo(envelope, held, SampledEnvelope::RELEASED_LEVEL, SampledEnvelope::LEVELS - 1));
        break;
    case 3:
        return SampledRegionText::describeOscillation(region.getTremolo(), FALSE);
    default:
        return SampledRegionText::describeOscillation(region.getVibrato(), TRUE);
    }
    return text;
}

double SampledInstrumentView::timeTo(const SampledEnvelope &envelope, double loss, int firstLevel, int lastLevel)
{
    int i;

    double from = loss;
    double seconds = 0.0;
    for (i = firstLevel; i <= lastLevel; i++)
    {
        const double way = Math::abs(envelope.getLevel(i) - from);
        seconds += way == 0.0 || envelope.getSpeed(i) == 0.0 ? 0.0 : way / envelope.getSpeed(i);
        from = envelope.getLevel(i);
        if (firstLevel > 0 && from >= SampledEnvelope::UNHEARD)
        {
            break;
        }
    }
    return seconds;
}

String SampledInstrumentView::getSoundText(const SampledRegion &region, int line) const
{
    const int key = getShownKey();
    String text;

    switch (line)
    {
    case 0:
        text = GeneralMidi::getNoteName(key);
        text += " sounds ";
        text += SampledRegionText::describePitch(region.pitchOf(key));
        text += ", ";
        text += SampledRegionText::describeFrequency(region.pitchOf(key));
        break;
    case 1:
        text = SampledRegionText::describeNumber(SampledVoiceMonitor::speedOf(region, key) / region.getSampleRate(), 3);
        text += " times the recording";
        break;
    case 2:
        text = SampledRegionText::describePitch(region.getLowPitch());
        text += " to ";
        text += SampledRegionText::describePitch(region.getHighPitch());
        break;
    case 3:
        return SampledRegionText::describeScale(region.getScale());
    default:
        return SampledRegionText::describeBalance(region.getBalance());
    }
    return text;
}

String SampledInstrumentView::describeElement(int number) const
{
    const SampledInstrumentPart element = SampledInstrumentPart::ofNumber(number);
    String text;

    switch (element.getSection())
    {
    case SampledInstrumentSection::REGION:
        text = "Sound ";
        text += String::valueOf(element.getRegion() + 1);
        text += " of ";
        text += String::valueOf(getInstrument()->getRegionCount());
        text += ", recorded at ";
        text += SampledRegionText::describePitch(getInstrument()->getRegion(element.getRegion()).getRootPitch());
        return text;
    case SampledInstrumentSection::ROOT:
        return "The pitch of the samples at their rate";
    case SampledInstrumentSection::SAMPLES:
        return "What was recorded, in samples of 16 bits";
    case SampledInstrumentSection::RATE:
        return "The samples of a second of the recording";
    case SampledInstrumentSection::LOOP:
        return getRegion()->hasLoop() ? "The end of the recording, played again and again while the note is heard"
                                      : "The start of the recording, which has no loop";
    case SampledInstrumentSection::ENVELOPE:
        return "The loudness with the key pressed, and after it is released";
    case SampledInstrumentSection::TREMOLO:
        return "A slow change of the loudness";
    case SampledInstrumentSection::VIBRATO:
        return "A slow change of the pitch";
    case SampledInstrumentSection::KEYS:
        return "The keys that play this sound";
    case SampledInstrumentSection::SCALE:
        return "How the pitch changes from a key to the next one";
    case SampledInstrumentSection::BALANCE:
        return "Where it is heard, from left to right";
    default:
        return "";
    }
}
