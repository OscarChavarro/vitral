#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRoll.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollNote.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

static const double BUTTON_HEIGHT = 24.0;
static const double SMALL_BUTTON = 18.0;
static const double OUTPUT_LEFT = 505.0;
static const double OUTPUT_WIDTH = 150.0;
/// The least width of the text that describes what is under the pointer, beside the output
static const double DESCRIPTION_WIDTH = 240.0;
static const double SLIDER_LABEL_WIDTH = 30.0;
static const double VALUE_WIDTH = 34.0;
static const double SLIDER_HEIGHT = 16.0;
static const double MINIMUM_THUMB = 24.0;
static const double MINIMUM_KEY_HEIGHT = 3.0;
static const double MAXIMUM_KEY_HEIGHT = 28.0;
static const double INITIAL_SECOND_WIDTH = 60.0;
static const double MAXIMUM_SECOND_WIDTH = 3000.0;
/// The place of what is heard in the view that follows it, from its left side
static const double FOLLOWED_PLACE = 0.3;
static const int STRIP_PART_COUNT = 6;
static const int ROLL_PART_COUNT = 15;
/// The parts of the strip of a track in the mixer, and the ones of the roll and its bar
const PianoRollPartKind STRIP_PARTS[STRIP_PART_COUNT] = {PianoRollPartKind::VOLUME,       PianoRollPartKind::PAN,
                                                         PianoRollPartKind::VOLUME_VALUE, PianoRollPartKind::PAN_VALUE,
                                                         PianoRollPartKind::MUTE,         PianoRollPartKind::SOLO};
const PianoRollPartKind ROLL_PARTS[ROLL_PART_COUNT] = {
    PianoRollPartKind::PLAY,         PianoRollPartKind::STOP,         PianoRollPartKind::TIME_ZOOM_OUT,
    PianoRollPartKind::TIME_ZOOM_IN, PianoRollPartKind::KEY_ZOOM_OUT, PianoRollPartKind::KEY_ZOOM_IN,
    PianoRollPartKind::FIT,          PianoRollPartKind::FOLLOW,       PianoRollPartKind::OUTPUT,
    PianoRollPartKind::RULER,        PianoRollPartKind::KEYS,         PianoRollPartKind::NOTES,
    PianoRollPartKind::MARKERS,      PianoRollPartKind::TIME_SCROLL,  PianoRollPartKind::KEY_SCROLL};

const double PianoRoll::TRACK_BAR_HEIGHT = 34.0;
const double PianoRoll::STRIP_HEIGHT = 76.0;
const double PianoRoll::STRIP_MINIMUM_WIDTH = 168.0;
const double PianoRoll::STRIP_MAXIMUM_WIDTH = 260.0;
const double PianoRoll::ROLL_BAR_HEIGHT = 34.0;
const double PianoRoll::RULER_HEIGHT = 20.0;
const double PianoRoll::MARKERS_HEIGHT = 22.0;
const double PianoRoll::SCROLL_SIZE = 12.0;
const double PianoRoll::PIANO_WIDTH = 48.0;
const double PianoRoll::NAMED_KEYS_WIDTH = 128.0;
const double PianoRoll::GAP = 6.0;
const double PianoRoll::MARKER_REACH = 4.0;

PianoRoll::PianoRoll(const ArrayList<PianoRollTrack> &inTracks, double inDuration, const String &inTitle,
                     double firstHue)
    : tracks(inTracks), duration(inDuration), title(inTitle), width(0.0), height(0.0),
      secondWidth(INITIAL_SECOND_WIDTH), keyHeight(MINIMUM_KEY_HEIGHT), firstSecond(0.0), keyScroll(0.0),
      mixerScroll(0.0), position(0.0), playing(FALSE), paused(FALSE), following(TRUE), framed(FALSE), selectedEvent(-1),
      hovered(PianoRollPartKind::NONE, -1, -1), outputName(""), outputNotice("")
{
    long i;
    int used = 0;
    for (i = 0; i < tracks.size(); i++)
    {
        const BOOLEAN empty = tracks.get(i).isEmpty();
        tracks.get(i).setVisible(!empty);
        if (!empty)
        {
            tracks.get(i).setColor(PastelColors::colorOf(firstHue, used));
            used++;
        }
    }
}

long PianoRoll::getTrackCount() const
{
    return tracks.size();
}

const PianoRollTrack &PianoRoll::getTrack(long index) const
{
    return tracks.get(index);
}

PianoRollTrack &PianoRoll::getTrack(long index)
{
    return tracks.get(index);
}

void PianoRoll::setPlayback(double inPosition, BOOLEAN inPlaying, BOOLEAN inPaused)
{
    position = inPosition;
    playing = inPlaying;
    paused = inPaused;
    if (playing && following)
    {
        setFirstSecond(position - FOLLOWED_PLACE * getNotesBox().getWidth() / secondWidth);
    }
}

void PianoRoll::setFollowing(BOOLEAN inFollowing)
{
    following = inFollowing;
}

void PianoRoll::setOutputName(const String &name)
{
    outputName = name;
    outputNotice = "";
}

void PianoRoll::setOutputNotice(const String &notice)
{
    outputNotice = notice;
}

void PianoRoll::selectEvent(long event)
{
    long i;
    long k;
    selectedEvent = event;
    for (i = 0; i < tracks.size(); i++)
    {
        PianoRollTrack &track = tracks.get(i);
        for (k = 0; k < track.getNoteCount(); k++)
        {
            if (track.getNote(k).getEvent() == event)
            {
                track.setVisible(TRUE);
                reveal(track.getNote(k).getStart());
                revealKey(track.getNote(k).getKey());
                return;
            }
        }
        for (k = 0; k < track.getMarkerCount(); k++)
        {
            if (track.getMarker(k).getEvent() == event)
            {
                track.setVisible(TRUE);
                reveal(track.getMarker(k).getTime());
                return;
            }
        }
    }
}

void PianoRoll::reveal(double time)
{
    const double span = getNotesBox().getWidth() / secondWidth;
    if (time < firstSecond || time > firstSecond + 0.95 * span)
    {
        setFirstSecond(time - 0.5 * span);
    }
}

void PianoRoll::revealKey(int key)
{
    const PianoRollBox area = getNotesBox();
    const double top = (KEY_COUNT - 1 - key) * keyHeight;
    if (top < keyScroll || top + keyHeight > keyScroll + area.getHeight())
    {
        setKeyScroll(top - 0.5 * area.getHeight());
    }
}

BOOLEAN PianoRoll::isAudible(long index) const
{
    long i;
    BOOLEAN anySolo = FALSE;
    for (i = 0; i < tracks.size(); i++)
    {
        anySolo = anySolo || tracks.get(i).isSoloed();
    }
    return !tracks.get(index).isMuted() && (!anySolo || tracks.get(index).isSoloed());
}

void PianoRoll::showAll(BOOLEAN visible)
{
    long i;
    for (i = 0; i < tracks.size(); i++)
    {
        tracks.get(i).setVisible(visible && !tracks.get(i).isEmpty());
    }
}

void PianoRoll::setHovered(const PianoRollPart &part)
{
    hovered = part;
}

void PianoRoll::reshape(double inWidth, double inHeight)
{
    width = inWidth;
    height = inHeight;
    if (!framed && width > 0.0 && height > 0.0)
    {
        framed = TRUE;
        fitKeys();
    }
    setSecondWidth(secondWidth);
    setFirstSecond(firstSecond);
    setKeyHeight(keyHeight);
    setKeyScroll(keyScroll);
    setMixerScroll(mixerScroll);
}

void PianoRoll::fit()
{
    setSecondWidth(0.0);
    setFirstSecond(0.0);
    fitKeys();
}

void PianoRoll::fitKeys()
{
    long i;
    long k;
    int lowest = KEY_COUNT;
    int highest = -1;
    for (i = 0; i < tracks.size(); i++)
    {
        const PianoRollTrack &track = tracks.get(i);
        if (!track.isVisible())
        {
            continue;
        }
        for (k = 0; k < track.getNoteCount(); k++)
        {
            lowest = Math::min(lowest, track.getNote(k).getKey());
            highest = Math::max(highest, track.getNote(k).getKey());
        }
    }
    if (highest < 0)
    {
        lowest = 36;
        highest = 84;
    }
    const double area = getNotesBox().getHeight();
    setKeyHeight(Math::min(16.0, area / (highest - lowest + 3)));
    const double middle = (KEY_COUNT - 0.5 * (highest + lowest + 1)) * keyHeight;
    setKeyScroll(middle - 0.5 * area);
}

void PianoRoll::zoomTime(double factor, double around)
{
    const double place = (around - firstSecond) * secondWidth;
    setSecondWidth(secondWidth * factor);
    setFirstSecond(around - place / secondWidth);
}

void PianoRoll::zoomKeys(double factor, double y)
{
    const double place = y - getNotesBox().getY();
    const double key = (keyScroll + place) / keyHeight;
    setKeyHeight(keyHeight * factor);
    setKeyScroll(key * keyHeight - place);
}

void PianoRoll::moveNotes(double dx, double dy)
{
    setFirstSecond(firstSecond - dx / secondWidth);
    setKeyScroll(keyScroll - dy);
}

void PianoRoll::setFirstSecond(double second)
{
    const double span = getNotesBox().getWidth() / secondWidth;
    firstSecond = Math::max(0.0, Math::min(duration - span, second));
}

void PianoRoll::setMixerScroll(double pixels)
{
    mixerScroll = Math::max(0.0, Math::min(getMixerWidth() - width, pixels));
}

void PianoRoll::moveMixer(double pixels)
{
    setMixerScroll(mixerScroll + pixels);
}

void PianoRoll::setSecondWidth(double pixels)
{
    const double whole = getNotesBox().getWidth() / Math::max(0.001, duration);
    secondWidth = Math::max(Math::max(0.001, whole), Math::min(MAXIMUM_SECOND_WIDTH, pixels));
}

void PianoRoll::setKeyHeight(double pixels)
{
    keyHeight = Math::max(Math::max(MINIMUM_KEY_HEIGHT, getNotesBox().getHeight() / KEY_COUNT),
                          Math::min(MAXIMUM_KEY_HEIGHT, pixels));
}

void PianoRoll::setKeyScroll(double pixels)
{
    keyScroll = Math::max(0.0, Math::min(KEY_COUNT * keyHeight - getNotesBox().getHeight(), pixels));
}

double PianoRoll::getXOf(double second) const
{
    return getNotesBox().getX() + (second - firstSecond) * secondWidth;
}

double PianoRoll::getSecondAt(double x) const
{
    return firstSecond + (x - getNotesBox().getX()) / secondWidth;
}

double PianoRoll::getYOf(int key) const
{
    return getNotesBox().getY() + (KEY_COUNT - 1 - key) * keyHeight - keyScroll;
}

int PianoRoll::getKeyAt(double y) const
{
    return KEY_COUNT - 1 - (int)(Math::floor((y - getNotesBox().getY() + keyScroll) / keyHeight));
}

double PianoRoll::getTrackButtonWidth() const
{
    return Math::max(16.0, Math::min(28.0, (width - 2.0 * 44.0 - 4.0 * GAP) / Math::max(1L, tracks.size()) - 3.0));
}

long PianoRoll::getStripCount() const
{
    long i;
    long count = 0;
    for (i = 0; i < tracks.size(); i++)
    {
        count += tracks.get(i).isEmpty() ? 0 : 1;
    }
    return count;
}

double PianoRoll::getStripWidth() const
{
    return Math::max(STRIP_MINIMUM_WIDTH, Math::min(STRIP_MAXIMUM_WIDTH, width / Math::max(1L, getStripCount())));
}

double PianoRoll::getMixerWidth() const
{
    return getStripWidth() * getStripCount();
}

BOOLEAN PianoRoll::isMixerScrolled() const
{
    return getMixerWidth() > width + 0.5;
}

PianoRollBox PianoRoll::getTrackPanelBox() const
{
    return PianoRollBox(0.0, 0.0, width, TRACK_BAR_HEIGHT);
}

PianoRollBox PianoRoll::getMixerPanelBox() const
{
    return PianoRollBox(0.0, TRACK_BAR_HEIGHT, width, STRIP_HEIGHT + (isMixerScrolled() ? SCROLL_SIZE : 0.0));
}

PianoRollBox PianoRoll::getRollBarBox() const
{
    return PianoRollBox(0.0, getMixerPanelBox().getBottom(), width,
                        isRollBarFolded() ? 2.0 * ROLL_BAR_HEIGHT : ROLL_BAR_HEIGHT);
}

BOOLEAN PianoRoll::isRollBarFolded() const
{
    return width < OUTPUT_LEFT + OUTPUT_WIDTH + DESCRIPTION_WIDTH;
}

PianoRollBox PianoRoll::getStripBox(int track) const
{
    long i;
    int place = 0;
    for (i = 0; i < track; i++)
    {
        place += tracks.get(i).isEmpty() ? 0 : 1;
    }
    return PianoRollBox(place * getStripWidth() - mixerScroll, TRACK_BAR_HEIGHT,
                        tracks.get(track).isEmpty() ? 0.0 : getStripWidth(), STRIP_HEIGHT);
}

BOOLEAN PianoRoll::hasNamedKeys() const
{
    long i;
    for (i = 0; i < tracks.size(); i++)
    {
        if (tracks.get(i).isVisible() && tracks.get(i).hasKeyNames())
        {
            return TRUE;
        }
    }
    return FALSE;
}

double PianoRoll::getKeysWidth() const
{
    return hasNamedKeys() && width > 5.0 * NAMED_KEYS_WIDTH ? NAMED_KEYS_WIDTH : PIANO_WIDTH;
}

PianoRollBox PianoRoll::getNotesBox() const
{
    const double left = getKeysWidth();
    const double top = getRollBarBox().getBottom() + RULER_HEIGHT;
    return PianoRollBox(left, top, Math::max(1.0, width - left - SCROLL_SIZE),
                        Math::max(1.0, height - top - MARKERS_HEIGHT - SCROLL_SIZE));
}

PianoRollBox PianoRoll::getBox(PianoRollPartKind kind, int track) const
{
    const PianoRollBox notes = getNotesBox();
    switch (kind)
    {
    case PianoRollPartKind::SHOW_ALL:
        return barButton(0.0, GAP, 44.0);
    case PianoRollPartKind::SHOW_NONE:
        return barButton(0.0, GAP + 48.0, 44.0);
    case PianoRollPartKind::TRACK:
        return barButton(0.0, 2.0 * GAP + 96.0 + track * (getTrackButtonWidth() + 3.0), getTrackButtonWidth());
    case PianoRollPartKind::MIXER:
        return getMixerPanelBox();
    case PianoRollPartKind::MIXER_SCROLL:
        return PianoRollBox(0.0, TRACK_BAR_HEIGHT + STRIP_HEIGHT, width, isMixerScrolled() ? SCROLL_SIZE : 0.0);
    case PianoRollPartKind::RULER:
        return PianoRollBox(notes.getX(), notes.getY() - RULER_HEIGHT, notes.getWidth(), RULER_HEIGHT);
    case PianoRollPartKind::KEYS:
        return PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
    case PianoRollPartKind::NOTES:
        return notes;
    case PianoRollPartKind::MARKERS:
        return PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), MARKERS_HEIGHT);
    case PianoRollPartKind::TIME_SCROLL:
        return PianoRollBox(notes.getX(), notes.getBottom() + MARKERS_HEIGHT, notes.getWidth(), SCROLL_SIZE);
    case PianoRollPartKind::KEY_SCROLL:
        return PianoRollBox(notes.getRight(), notes.getY(), SCROLL_SIZE, notes.getHeight());
    case PianoRollPartKind::VOLUME:
    case PianoRollPartKind::PAN:
    case PianoRollPartKind::VOLUME_VALUE:
    case PianoRollPartKind::PAN_VALUE:
    case PianoRollPartKind::MUTE:
    case PianoRollPartKind::SOLO:
        return getStripPartBox(kind, getStripBox(track));
    default:
        return getRollButtonBox(kind, getRollBarBox().getY());
    }
}

PianoRollBox PianoRoll::barButton(double top, double x, double buttonWidth)
{
    return PianoRollBox(x, top + 0.5 * (TRACK_BAR_HEIGHT - BUTTON_HEIGHT), buttonWidth, BUTTON_HEIGHT);
}

PianoRollBox PianoRoll::getRollButtonBox(PianoRollPartKind kind, double top) const
{
    switch (kind)
    {
    case PianoRollPartKind::PLAY:
        return barButton(top, GAP, 34.0);
    case PianoRollPartKind::STOP:
        return barButton(top, GAP + 38.0, 34.0);
    case PianoRollPartKind::TIME_ZOOM_OUT:
        return barButton(top, 250.0, 24.0);
    case PianoRollPartKind::TIME_ZOOM_IN:
        return barButton(top, 277.0, 24.0);
    case PianoRollPartKind::KEY_ZOOM_OUT:
        return barButton(top, 346.0, 24.0);
    case PianoRollPartKind::KEY_ZOOM_IN:
        return barButton(top, 373.0, 24.0);
    case PianoRollPartKind::FIT:
        return barButton(top, 407.0, 34.0);
    case PianoRollPartKind::FOLLOW:
        return barButton(top, 445.0, 54.0);
    case PianoRollPartKind::OUTPUT:
        return barButton(isRollBarFolded() ? top + ROLL_BAR_HEIGHT : top, isRollBarFolded() ? GAP : OUTPUT_LEFT,
                         outputName.length() == 0 ? 0.0 : OUTPUT_WIDTH);
    default:
        return PianoRollBox(0.0, 0.0, 0.0, 0.0);
    }
}

PianoRollBox PianoRoll::getStripPartBox(PianoRollPartKind kind, const PianoRollBox &strip)
{
    const double left = strip.getX() + GAP;
    const double right = strip.getRight() - GAP;
    const double first = strip.getY() + 30.0;
    const double second = first + 22.0;
    const double slider = Math::max(0.0, right - VALUE_WIDTH - left - SLIDER_LABEL_WIDTH);
    switch (kind)
    {
    case PianoRollPartKind::VOLUME:
        return PianoRollBox(left + SLIDER_LABEL_WIDTH, first, slider, SLIDER_HEIGHT);
    case PianoRollPartKind::PAN:
        return PianoRollBox(left + SLIDER_LABEL_WIDTH, second, slider, SLIDER_HEIGHT);
    case PianoRollPartKind::VOLUME_VALUE:
        return PianoRollBox(right - VALUE_WIDTH, first, VALUE_WIDTH, SLIDER_HEIGHT);
    case PianoRollPartKind::PAN_VALUE:
        return PianoRollBox(right - VALUE_WIDTH, second, VALUE_WIDTH, SLIDER_HEIGHT);
    case PianoRollPartKind::MUTE:
        return PianoRollBox(right - 2.0 * SMALL_BUTTON - 3.0, strip.getY() + 6.0, SMALL_BUTTON, SMALL_BUTTON);
    default:
        return PianoRollBox(right - SMALL_BUTTON, strip.getY() + 6.0, SMALL_BUTTON, SMALL_BUTTON);
    }
}

PianoRollBox PianoRoll::getThumbBox(PianoRollPartKind kind) const
{
    const PianoRollBox bar = getBox(kind, -1);
    switch (kind)
    {
    case PianoRollPartKind::MIXER_SCROLL:
        return thumbAcross(bar, mixerScroll, width, getMixerWidth());
    case PianoRollPartKind::TIME_SCROLL:
        return thumbAcross(bar, firstSecond * secondWidth, bar.getWidth(), duration * secondWidth);
    default:
    {
        const double whole = KEY_COUNT * keyHeight;
        const double size =
            Math::min(bar.getHeight(), Math::max(MINIMUM_THUMB, bar.getHeight() * bar.getHeight() / whole));
        const double free = whole - bar.getHeight();
        const double top = free <= 0.0 ? 0.0 : keyScroll / free * (bar.getHeight() - size);
        return PianoRollBox(bar.getX(), bar.getY() + top, bar.getWidth(), size);
    }
    }
}

PianoRollBox PianoRoll::thumbAcross(const PianoRollBox &bar, double first, double seen, double whole)
{
    const double size =
        Math::min(bar.getWidth(), Math::max(MINIMUM_THUMB, bar.getWidth() * seen / Math::max(0.001, whole)));
    const double free = whole - seen;
    const double left = free <= 0.0 ? 0.0 : first / free * (bar.getWidth() - size);
    return PianoRollBox(bar.getX() + left, bar.getY(), size, bar.getHeight());
}

void PianoRoll::moveThumb(PianoRollPartKind kind, double place)
{
    const PianoRollBox bar = getBox(kind, -1);
    const PianoRollBox thumb = getThumbBox(kind);
    switch (kind)
    {
    case PianoRollPartKind::MIXER_SCROLL:
        setMixerScroll(partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth()) * (getMixerWidth() - width));
        break;
    case PianoRollPartKind::TIME_SCROLL:
        setFirstSecond(partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth()) *
                       (duration - bar.getWidth() / secondWidth));
        break;
    default:
        setKeyScroll(partOf(place - bar.getY(), bar.getHeight() - thumb.getHeight()) *
                     (KEY_COUNT * keyHeight - bar.getHeight()));
        break;
    }
}

double PianoRoll::partOf(double place, double whole)
{
    return whole <= 0.0 ? 0.0 : Math::max(0.0, Math::min(1.0, place / whole));
}

int PianoRoll::getSliderValueAt(PianoRollPartKind kind, int track, double x) const
{
    const PianoRollBox box = getBox(kind, track);
    return (int)(Math::round(127.0 * partOf(x - box.getX(), box.getWidth())));
}

PianoRollBox PianoRoll::getNoteBox(const PianoRollNote &note) const
{
    return PianoRollBox(getXOf(note.getStart()), getYOf(note.getKey()),
                        Math::max(2.0, (note.getEnd() - note.getStart()) * secondWidth), keyHeight);
}

PianoRollPart PianoRoll::findPart(double x, double y) const
{
    long i;
    if (getTrackPanelBox().contains(x, y))
    {
        return findTrackButton(x, y);
    }
    if (getMixerPanelBox().contains(x, y))
    {
        return findMixerPart(x, y);
    }
    for (i = 0; i < ROLL_PART_COUNT; i++)
    {
        const PianoRollPartKind kind = ROLL_PARTS[i];
        if (getBox(kind, -1).contains(x, y))
        {
            if (kind == PianoRollPartKind::NOTES)
            {
                return findNote(x, y);
            }
            if (kind == PianoRollPartKind::MARKERS)
            {
                return findMarker(x);
            }
            return PianoRollPart(kind, -1, -1);
        }
    }
    return PianoRollPart(PianoRollPartKind::NONE, -1, -1);
}

PianoRollPart PianoRoll::findTrackButton(double x, double y) const
{
    long i;
    if (getBox(PianoRollPartKind::SHOW_ALL, -1).contains(x, y))
    {
        return PianoRollPart(PianoRollPartKind::SHOW_ALL, -1, -1);
    }
    if (getBox(PianoRollPartKind::SHOW_NONE, -1).contains(x, y))
    {
        return PianoRollPart(PianoRollPartKind::SHOW_NONE, -1, -1);
    }
    for (i = 0; i < tracks.size(); i++)
    {
        if (getBox(PianoRollPartKind::TRACK, i).contains(x, y) && !tracks.get(i).isEmpty())
        {
            return PianoRollPart(PianoRollPartKind::TRACK, i, -1);
        }
    }
    return PianoRollPart(PianoRollPartKind::NONE, -1, -1);
}

PianoRollPart PianoRoll::findMixerPart(double x, double y) const
{
    long i;
    long k;
    if (getBox(PianoRollPartKind::MIXER_SCROLL, -1).contains(x, y))
    {
        return PianoRollPart(PianoRollPartKind::MIXER_SCROLL, -1, -1);
    }
    for (i = 0; i < tracks.size(); i++)
    {
        if (!getStripBox(i).contains(x, y))
        {
            continue;
        }
        for (k = 0; k < STRIP_PART_COUNT; k++)
        {
            if (getBox(STRIP_PARTS[k], i).contains(x, y))
            {
                return PianoRollPart(STRIP_PARTS[k], i, -1);
            }
        }
        return PianoRollPart(PianoRollPartKind::MIXER, i, -1);
    }
    return PianoRollPart(PianoRollPartKind::MIXER, -1, -1);
}

PianoRollPart PianoRoll::findNote(double x, double y) const
{
    long i;
    long k;
    const double margin = 2.0 / secondWidth;
    const double second = getSecondAt(x);
    const int key = getKeyAt(y);
    for (i = tracks.size() - 1; i >= 0; i--)
    {
        const PianoRollTrack &track = tracks.get(i);
        if (!track.isVisible())
        {
            continue;
        }
        for (k = track.getNoteCount() - 1; k >= 0; k--)
        {
            const PianoRollNote &note = track.getNote(k);
            if (note.getKey() == key && second >= note.getStart() - margin &&
                second <= Math::max(note.getEnd(), note.getStart() + margin) + margin)
            {
                return PianoRollPart(PianoRollPartKind::NOTE, i, k);
            }
        }
    }
    return PianoRollPart(PianoRollPartKind::NOTES, -1, -1);
}

PianoRollPart PianoRoll::findMarker(double x) const
{
    long i;
    long k;
    PianoRollPart found(PianoRollPartKind::MARKERS, -1, -1);
    double best = MARKER_REACH;
    for (i = 0; i < tracks.size(); i++)
    {
        const PianoRollTrack &track = tracks.get(i);
        if (!track.isVisible())
        {
            continue;
        }
        for (k = 0; k < track.getMarkerCount(); k++)
        {
            const double distance = Math::abs(getXOf(track.getMarker(k).getTime()) - x);
            if (distance < best)
            {
                best = distance;
                found = PianoRollPart(PianoRollPartKind::MARKER, i, k);
            }
        }
    }
    return found;
}

String PianoRoll::describe(const PianoRollPart &part) const
{
    if (part.getTrack() < 0)
    {
        return describeButton(part.getKind());
    }
    const PianoRollTrack &track = tracks.get(part.getTrack());
    String label("channel ");
    String text;
    label += String::valueOf(track.getNumber());
    switch (part.getKind())
    {
    case PianoRollPartKind::NOTE:
    {
        const PianoRollNote &note = track.getNote(part.getElement());
        text += label;
        text += ": ";
        text += getKeyName(track, note.getKey());
        text += ", velocity ";
        text += String::valueOf(note.getVelocity());
        text += ", at ";
        text += MediaPlayerBar::formatTime(note.getStart());
        text += ", for ";
        text += MediaPlayerBar::formatTime(note.getEnd() - note.getStart());
        break;
    }
    case PianoRollPartKind::MARKER:
        text += track.getMarker(part.getElement()).getText();
        text += ", at ";
        text += MediaPlayerBar::formatTime(track.getMarker(part.getElement()).getTime());
        break;
    case PianoRollPartKind::TRACK:
        text += track.isVisible() ? "hide " : "show ";
        text += label;
        text += ": ";
        text += track.getName();
        break;
    case PianoRollPartKind::MUTE:
        text += "mute ";
        text += label;
        break;
    case PianoRollPartKind::SOLO:
        text += "hear only ";
        text += label;
        break;
    case PianoRollPartKind::VOLUME_VALUE:
        text += "follow the volume of the music in ";
        text += label;
        break;
    case PianoRollPartKind::PAN_VALUE:
        text += "follow the pan of the music in ";
        text += label;
        break;
    default:
        text += label;
        text += ": ";
        text += track.getName();
        break;
    }
    return text;
}

String PianoRoll::describeButton(PianoRollPartKind kind) const
{
    String text;
    switch (kind)
    {
    case PianoRollPartKind::SHOW_ALL:
        return "show every channel of the music";
    case PianoRollPartKind::SHOW_NONE:
        return "show no channel";
    case PianoRollPartKind::FIT:
        return "show the whole music";
    case PianoRollPartKind::FOLLOW:
        return "move the roll with the music while it plays";
    case PianoRollPartKind::RULER:
        return "go to a moment of the music";
    case PianoRollPartKind::OUTPUT:
        if (outputNotice.length() > 0)
        {
            return outputNotice;
        }
        text += "heard in ";
        text += outputName;
        text += ": click for another output";
        return text;
    default:
        return "";
    }
}

String PianoRoll::getKeyName(const PianoRollTrack &track, int key)
{
    String name = track.getKeyName(key);
    if (name.length() == 0)
    {
        name = GeneralMidi::getNoteName(key);
    }
    return name;
}
