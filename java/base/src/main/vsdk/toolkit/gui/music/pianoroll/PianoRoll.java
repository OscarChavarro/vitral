package vsdk.toolkit.gui.music.pianoroll;

import java.util.ArrayList;

import vsdk.toolkit.common.color.PastelColors;
import vsdk.toolkit.gui.media.MediaPlayerBar;
import vsdk.toolkit.media.music.GeneralMidi;

/**
The state of the view of a music as the roll of a pianola: the notes of its
tracks against the time, one row for each key of the piano. It has three
panels, one under the other:
- the bar of the tracks, which chooses the ones shown, each one with a pastel
  color of its own;
- the mixer, with the volume, the pan, the mute and the solo of each track that
  the music uses, in one row that scrolls sideways when it does not fit;
- the roll, under a bar that plays, pauses, stops and zooms: a ruler of the
  time, the keys of the piano at the left, the notes, the other events under
  them, and the scroll bars.

It decides where everything is, in pixels from the upper left corner of the
surface, and what is under a point, and knows nothing about how the music is
stored, played or drawn: `PianoRollController` takes the events of the user to
it, and `PianoRollPainter` gives what to draw.
*/
public class PianoRoll
{
    public static final double TRACK_BAR_HEIGHT = 34.0;
    public static final double STRIP_HEIGHT = 76.0;
    public static final double STRIP_MINIMUM_WIDTH = 168.0;
    public static final double STRIP_MAXIMUM_WIDTH = 260.0;
    public static final double ROLL_BAR_HEIGHT = 34.0;
    public static final double RULER_HEIGHT = 20.0;
    public static final double MARKERS_HEIGHT = 22.0;
    public static final double SCROLL_SIZE = 12.0;
    public static final double PIANO_WIDTH = 48.0;
    /// The width of the keys when they have names of their own
    public static final double NAMED_KEYS_WIDTH = 128.0;
    public static final double GAP = 6.0;
    public static final int KEY_COUNT = 128;
    /// How far the pointer finds a marker, in pixels
    public static final double MARKER_REACH = 4.0;

    private static final double BUTTON_HEIGHT = 24.0;
    private static final double SMALL_BUTTON = 18.0;
    private static final double OUTPUT_LEFT = 505.0;
    private static final double OUTPUT_WIDTH = 150.0;
    /// The least width of the text that describes what is under the pointer, beside the output
    private static final double DESCRIPTION_WIDTH = 240.0;
    private static final double SLIDER_LABEL_WIDTH = 30.0;
    private static final double VALUE_WIDTH = 34.0;
    private static final double SLIDER_HEIGHT = 16.0;
    private static final double MINIMUM_THUMB = 24.0;
    private static final double MINIMUM_KEY_HEIGHT = 3.0;
    private static final double MAXIMUM_KEY_HEIGHT = 28.0;
    private static final double INITIAL_SECOND_WIDTH = 60.0;
    private static final double MAXIMUM_SECOND_WIDTH = 3000.0;
    /// The place of what is heard in the view that follows it, from its left side
    private static final double FOLLOWED_PLACE = 0.3;

    /// The parts of the strip of a track in the mixer, and the ones of the roll and its bar
    private static final PianoRollPartKind[] STRIP_PARTS = {
        PianoRollPartKind.VOLUME, PianoRollPartKind.PAN, PianoRollPartKind.VOLUME_VALUE, PianoRollPartKind.PAN_VALUE,
        PianoRollPartKind.MUTE, PianoRollPartKind.SOLO
    };
    private static final PianoRollPartKind[] ROLL_PARTS = {
        PianoRollPartKind.PLAY, PianoRollPartKind.STOP, PianoRollPartKind.TIME_ZOOM_OUT,
        PianoRollPartKind.TIME_ZOOM_IN, PianoRollPartKind.KEY_ZOOM_OUT, PianoRollPartKind.KEY_ZOOM_IN,
        PianoRollPartKind.FIT, PianoRollPartKind.FOLLOW, PianoRollPartKind.OUTPUT, PianoRollPartKind.RULER,
        PianoRollPartKind.KEYS, PianoRollPartKind.NOTES, PianoRollPartKind.MARKERS,
        PianoRollPartKind.TIME_SCROLL, PianoRollPartKind.KEY_SCROLL
    };

    private final ArrayList<PianoRollTrack> tracks;
    private final double duration;
    private final String title;
    private double width;
    private double height;
    /// The pixels of a second and of a key
    private double secondWidth;
    private double keyHeight;
    /// The second at the left side of the notes, and the pixels over their upper side from the highest key
    private double firstSecond;
    private double keyScroll;
    private double mixerScroll;
    private double position;
    private boolean playing;
    private boolean paused;
    private boolean following;
    private boolean framed;
    /// The event shown as selected, or -1
    private int selectedEvent;
    private PianoRollPart hovered;
    /// Where the music is heard, empty when it is only seen, and why it is not heard elsewhere
    private String outputName;
    private String outputNotice;

    /**
    @param firstHue the hue of the first track, in degrees: a random one gives
    different colors each time
    */
    public PianoRoll(ArrayList<PianoRollTrack> inTracks, double inDuration, String inTitle, double firstHue)
    {
        tracks = new ArrayList<PianoRollTrack>(inTracks);
        duration = inDuration;
        title = inTitle;
        width = 0.0;
        height = 0.0;
        secondWidth = INITIAL_SECOND_WIDTH;
        keyHeight = MINIMUM_KEY_HEIGHT;
        firstSecond = 0.0;
        keyScroll = 0.0;
        mixerScroll = 0.0;
        position = 0.0;
        playing = false;
        paused = false;
        following = true;
        framed = false;
        selectedEvent = -1;
        hovered = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        outputName = "";
        outputNotice = "";
        int used = 0;
        for ( int i = 0; i < tracks.size(); i++ ) {
            final boolean empty = tracks.get(i).isEmpty();
            tracks.get(i).setVisible(!empty);
            if ( !empty ) {
                tracks.get(i).setColor(PastelColors.colorOf(firstHue, used));
                used++;
            }
        }
    }

    //= What it shows ==========================================================

    public int getTrackCount()
    {
        return tracks.size();
    }

    public PianoRollTrack getTrack(int index)
    {
        return tracks.get(index);
    }

    /**
    The seconds of the music
    */
    public double getDuration()
    {
        return duration;
    }

    public String getTitle()
    {
        return title;
    }

    /**
    The second that is heard, or where the music starts when it is played
    */
    public double getPosition()
    {
        return position;
    }

    /**
    Whether the music plays, and whether it waits where it was paused
    */
    public boolean isPlaying()
    {
        return playing;
    }

    public boolean isPaused()
    {
        return paused;
    }

    /**
    Takes the state of what plays the music; the view goes with it when it
    follows it
    */
    public void setPlayback(double inPosition, boolean inPlaying, boolean inPaused)
    {
        position = inPosition;
        playing = inPlaying;
        paused = inPaused;
        if ( playing && following ) {
            setFirstSecond(position - FOLLOWED_PLACE * getNotesBox().getWidth() / secondWidth);
        }
    }

    /**
    Whether the roll moves with what is heard while it plays
    */
    public boolean isFollowing()
    {
        return following;
    }

    public void setFollowing(boolean inFollowing)
    {
        following = inFollowing;
    }

    /**
    The name of the output where the music is heard, or an empty text when it is
    only seen
    */
    public String getOutputName()
    {
        return outputName;
    }

    public void setOutputName(String name)
    {
        outputName = name;
        outputNotice = "";
    }

    /**
    Why the music is not heard in another output, said at its button
    */
    public void setOutputNotice(String notice)
    {
        outputNotice = notice;
    }

    public int getSelectedEvent()
    {
        return selectedEvent;
    }

    /**
    Selects the note or the marker of an event, and brings it to the view when it
    is out of it; -1 selects nothing
    */
    public void selectEvent(int event)
    {
        selectedEvent = event;
        for ( int i = 0; i < tracks.size(); i++ ) {
            final PianoRollTrack track = tracks.get(i);
            for ( int k = 0; k < track.getNoteCount(); k++ ) {
                if ( track.getNote(k).getEvent() == event ) {
                    track.setVisible(true);
                    reveal(track.getNote(k).getStart());
                    revealKey(track.getNote(k).getKey());
                    return;
                }
            }
            for ( int k = 0; k < track.getMarkerCount(); k++ ) {
                if ( track.getMarker(k).getEvent() == event ) {
                    track.setVisible(true);
                    reveal(track.getMarker(k).getTime());
                    return;
                }
            }
        }
    }

    /**
    Brings a second to the view when it is out of it
    */
    public void reveal(double time)
    {
        final double span = getNotesBox().getWidth() / secondWidth;
        if ( time < firstSecond || time > firstSecond + 0.95 * span ) {
            setFirstSecond(time - 0.5 * span);
        }
    }

    private void revealKey(int key)
    {
        final PianoRollBox area = getNotesBox();
        final double top = (KEY_COUNT - 1 - key) * keyHeight;
        if ( top < keyScroll || top + keyHeight > keyScroll + area.getHeight() ) {
            setKeyScroll(top - 0.5 * area.getHeight());
        }
    }

    /**
    Whether a track is heard: it is not muted, and no other one is alone
    */
    public boolean isAudible(int index)
    {
        boolean anySolo = false;
        for ( int i = 0; i < tracks.size(); i++ ) {
            anySolo = anySolo || tracks.get(i).isSoloed();
        }
        return !tracks.get(index).isMuted() && (!anySolo || tracks.get(index).isSoloed());
    }

    /**
    Shows every track that the music uses, or none
    */
    public void showAll(boolean visible)
    {
        for ( int i = 0; i < tracks.size(); i++ ) {
            tracks.get(i).setVisible(visible && !tracks.get(i).isEmpty());
        }
    }

    public PianoRollPart getHovered()
    {
        return hovered;
    }

    public void setHovered(PianoRollPart part)
    {
        hovered = part;
    }

    //= The view ===============================================================

    /**
    The size of the surface. The first time, the rows take the height that shows
    every key of the music.
    */
    public void reshape(double inWidth, double inHeight)
    {
        width = inWidth;
        height = inHeight;
        if ( !framed && width > 0.0 && height > 0.0 ) {
            framed = true;
            fitKeys();
        }
        setSecondWidth(secondWidth);
        setFirstSecond(firstSecond);
        setKeyHeight(keyHeight);
        setKeyScroll(keyScroll);
        setMixerScroll(mixerScroll);
    }

    public double getWidth()
    {
        return width;
    }

    public double getHeight()
    {
        return height;
    }

    public double getSecondWidth()
    {
        return secondWidth;
    }

    public double getKeyHeight()
    {
        return keyHeight;
    }

    public double getFirstSecond()
    {
        return firstSecond;
    }

    /**
    Shows the whole music: all of its time and all of its keys
    */
    public void fit()
    {
        setSecondWidth(0.0);
        setFirstSecond(0.0);
        fitKeys();
    }

    private void fitKeys()
    {
        int lowest = KEY_COUNT;
        int highest = -1;
        for ( int i = 0; i < tracks.size(); i++ ) {
            final PianoRollTrack track = tracks.get(i);
            if ( !track.isVisible() ) {
                continue;
            }
            for ( int k = 0; k < track.getNoteCount(); k++ ) {
                lowest = Math.min(lowest, track.getNote(k).getKey());
                highest = Math.max(highest, track.getNote(k).getKey());
            }
        }
        if ( highest < 0 ) {
            lowest = 36;
            highest = 84;
        }
        final double area = getNotesBox().getHeight();
        setKeyHeight(Math.min(16.0, area / (highest - lowest + 3)));
        final double middle = (KEY_COUNT - 0.5 * (highest + lowest + 1)) * keyHeight;
        setKeyScroll(middle - 0.5 * area);
    }

    /**
    Zooms the time around a second that stays where it is
    */
    public void zoomTime(double factor, double around)
    {
        final double place = (around - firstSecond) * secondWidth;
        setSecondWidth(secondWidth * factor);
        setFirstSecond(around - place / secondWidth);
    }

    /**
    Zooms the keys around a point of the surface that stays where it is
    */
    public void zoomKeys(double factor, double y)
    {
        final double place = y - getNotesBox().getY();
        final double key = (keyScroll + place) / keyHeight;
        setKeyHeight(keyHeight * factor);
        setKeyScroll(key * keyHeight - place);
    }

    /**
    Moves the notes some pixels, to the right and down
    */
    public void moveNotes(double dx, double dy)
    {
        setFirstSecond(firstSecond - dx / secondWidth);
        setKeyScroll(keyScroll - dy);
    }

    public void setFirstSecond(double second)
    {
        final double span = getNotesBox().getWidth() / secondWidth;
        firstSecond = Math.max(0.0, Math.min(duration - span, second));
    }

    public void setMixerScroll(double pixels)
    {
        mixerScroll = Math.max(0.0, Math.min(getMixerWidth() - width, pixels));
    }

    public void moveMixer(double pixels)
    {
        setMixerScroll(mixerScroll + pixels);
    }

    private void setSecondWidth(double pixels)
    {
        final double whole = getNotesBox().getWidth() / Math.max(0.001, duration);
        secondWidth = Math.max(Math.max(0.001, whole), Math.min(MAXIMUM_SECOND_WIDTH, pixels));
    }

    private void setKeyHeight(double pixels)
    {
        keyHeight = Math.max(Math.max(MINIMUM_KEY_HEIGHT, getNotesBox().getHeight() / KEY_COUNT),
            Math.min(MAXIMUM_KEY_HEIGHT, pixels));
    }

    private void setKeyScroll(double pixels)
    {
        keyScroll = Math.max(0.0, Math.min(KEY_COUNT * keyHeight - getNotesBox().getHeight(), pixels));
    }

    /**
    The horizontal place of a second, and the second of a place
    */
    public double getXOf(double second)
    {
        return getNotesBox().getX() + (second - firstSecond) * secondWidth;
    }

    public double getSecondAt(double x)
    {
        return firstSecond + (x - getNotesBox().getX()) / secondWidth;
    }

    /**
    The upper side of the row of a key, and the key of a place
    */
    public double getYOf(int key)
    {
        return getNotesBox().getY() + (KEY_COUNT - 1 - key) * keyHeight - keyScroll;
    }

    public int getKeyAt(double y)
    {
        return KEY_COUNT - 1 - (int)Math.floor((y - getNotesBox().getY() + keyScroll) / keyHeight);
    }

    //= Where the parts are ====================================================

    private double getTrackButtonWidth()
    {
        return Math.max(16.0, Math.min(28.0, (width - 2.0 * 44.0 - 4.0 * GAP) / Math.max(1, tracks.size()) - 3.0));
    }

    /**
    The tracks that the mixer shows: the ones that the music uses
    */
    public int getStripCount()
    {
        int count = 0;
        for ( int i = 0; i < tracks.size(); i++ ) {
            count += tracks.get(i).isEmpty() ? 0 : 1;
        }
        return count;
    }

    private double getStripWidth()
    {
        return Math.max(STRIP_MINIMUM_WIDTH, Math.min(STRIP_MAXIMUM_WIDTH, width / Math.max(1, getStripCount())));
    }

    private double getMixerWidth()
    {
        return getStripWidth() * getStripCount();
    }

    private boolean isMixerScrolled()
    {
        return getMixerWidth() > width + 0.5;
    }

    /**
    The panel of the tracks, the one of the mixer and the one of the roll
    */
    public PianoRollBox getTrackPanelBox()
    {
        return new PianoRollBox(0.0, 0.0, width, TRACK_BAR_HEIGHT);
    }

    public PianoRollBox getMixerPanelBox()
    {
        return new PianoRollBox(0.0, TRACK_BAR_HEIGHT, width, STRIP_HEIGHT + (isMixerScrolled() ? SCROLL_SIZE : 0.0));
    }

    /**
    The bar of the roll has a second row, with the output and the description, when they do not fit in the first one
    */
    public PianoRollBox getRollBarBox()
    {
        return new PianoRollBox(0.0, getMixerPanelBox().getBottom(), width,
            isRollBarFolded() ? 2.0 * ROLL_BAR_HEIGHT : ROLL_BAR_HEIGHT);
    }

    private boolean isRollBarFolded()
    {
        return width < OUTPUT_LEFT + OUTPUT_WIDTH + DESCRIPTION_WIDTH;
    }

    /**
    The strip of the mixer of a track, which may be out of the surface; it has no
    width for a track that the music does not use
    */
    public PianoRollBox getStripBox(int track)
    {
        int place = 0;
        for ( int i = 0; i < track; i++ ) {
            place += tracks.get(i).isEmpty() ? 0 : 1;
        }
        return new PianoRollBox(place * getStripWidth() - mixerScroll, TRACK_BAR_HEIGHT,
            tracks.get(track).isEmpty() ? 0.0 : getStripWidth(), STRIP_HEIGHT);
    }

    /**
    Whether the visible tracks have keys with names of their own
    */
    public boolean hasNamedKeys()
    {
        for ( int i = 0; i < tracks.size(); i++ ) {
            if ( tracks.get(i).isVisible() && tracks.get(i).hasKeyNames() ) {
                return true;
            }
        }
        return false;
    }

    private double getKeysWidth()
    {
        return hasNamedKeys() && width > 5.0 * NAMED_KEYS_WIDTH ? NAMED_KEYS_WIDTH : PIANO_WIDTH;
    }

    public PianoRollBox getNotesBox()
    {
        final double left = getKeysWidth();
        final double top = getRollBarBox().getBottom() + RULER_HEIGHT;
        return new PianoRollBox(left, top, Math.max(1.0, width - left - SCROLL_SIZE),
            Math.max(1.0, height - top - MARKERS_HEIGHT - SCROLL_SIZE));
    }

    /**
    The box of a part that is always in the same place, or of a part of a track
    @param track the index of the track for the parts of one, or -1
    */
    public PianoRollBox getBox(PianoRollPartKind kind, int track)
    {
        final PianoRollBox notes = getNotesBox();
        switch ( kind ) {
          case SHOW_ALL:
            return barButton(0.0, GAP, 44.0);
          case SHOW_NONE:
            return barButton(0.0, GAP + 48.0, 44.0);
          case TRACK:
            return barButton(0.0, 2.0 * GAP + 96.0 + track * (getTrackButtonWidth() + 3.0), getTrackButtonWidth());
          case MIXER:
            return getMixerPanelBox();
          case MIXER_SCROLL:
            return new PianoRollBox(0.0, TRACK_BAR_HEIGHT + STRIP_HEIGHT, width, isMixerScrolled() ? SCROLL_SIZE : 0.0);
          case RULER:
            return new PianoRollBox(notes.getX(), notes.getY() - RULER_HEIGHT, notes.getWidth(), RULER_HEIGHT);
          case KEYS:
            return new PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
          case NOTES:
            return notes;
          case MARKERS:
            return new PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), MARKERS_HEIGHT);
          case TIME_SCROLL:
            return new PianoRollBox(notes.getX(), notes.getBottom() + MARKERS_HEIGHT, notes.getWidth(), SCROLL_SIZE);
          case KEY_SCROLL:
            return new PianoRollBox(notes.getRight(), notes.getY(), SCROLL_SIZE, notes.getHeight());
          case VOLUME:
          case PAN:
          case VOLUME_VALUE:
          case PAN_VALUE:
          case MUTE:
          case SOLO:
            return getStripPartBox(kind, getStripBox(track));
          default:
            return getRollButtonBox(kind, getRollBarBox().getY());
        }
    }

    private static PianoRollBox barButton(double top, double x, double buttonWidth)
    {
        return new PianoRollBox(x, top + 0.5 * (TRACK_BAR_HEIGHT - BUTTON_HEIGHT), buttonWidth, BUTTON_HEIGHT);
    }

    private PianoRollBox getRollButtonBox(PianoRollPartKind kind, double top)
    {
        switch ( kind ) {
          case PLAY:
            return barButton(top, GAP, 34.0);
          case STOP:
            return barButton(top, GAP + 38.0, 34.0);
          case TIME_ZOOM_OUT:
            return barButton(top, 250.0, 24.0);
          case TIME_ZOOM_IN:
            return barButton(top, 277.0, 24.0);
          case KEY_ZOOM_OUT:
            return barButton(top, 346.0, 24.0);
          case KEY_ZOOM_IN:
            return barButton(top, 373.0, 24.0);
          case FIT:
            return barButton(top, 407.0, 34.0);
          case FOLLOW:
            return barButton(top, 445.0, 54.0);
          case OUTPUT:
            return barButton(isRollBarFolded() ? top + ROLL_BAR_HEIGHT : top, isRollBarFolded() ? GAP : OUTPUT_LEFT,
                outputName.length() == 0 ? 0.0 : OUTPUT_WIDTH);
          default:
            return new PianoRollBox(0.0, 0.0, 0.0, 0.0);
        }
    }

    private static PianoRollBox getStripPartBox(PianoRollPartKind kind, PianoRollBox strip)
    {
        final double left = strip.getX() + GAP;
        final double right = strip.getRight() - GAP;
        final double first = strip.getY() + 30.0;
        final double second = first + 22.0;
        final double slider = Math.max(0.0, right - VALUE_WIDTH - left - SLIDER_LABEL_WIDTH);
        switch ( kind ) {
          case VOLUME:
            return new PianoRollBox(left + SLIDER_LABEL_WIDTH, first, slider, SLIDER_HEIGHT);
          case PAN:
            return new PianoRollBox(left + SLIDER_LABEL_WIDTH, second, slider, SLIDER_HEIGHT);
          case VOLUME_VALUE:
            return new PianoRollBox(right - VALUE_WIDTH, first, VALUE_WIDTH, SLIDER_HEIGHT);
          case PAN_VALUE:
            return new PianoRollBox(right - VALUE_WIDTH, second, VALUE_WIDTH, SLIDER_HEIGHT);
          case MUTE:
            return new PianoRollBox(right - 2.0 * SMALL_BUTTON - 3.0, strip.getY() + 6.0, SMALL_BUTTON, SMALL_BUTTON);
          default:
            return new PianoRollBox(right - SMALL_BUTTON, strip.getY() + 6.0, SMALL_BUTTON, SMALL_BUTTON);
        }
    }

    /**
    The part of a scroll bar (MIXER_SCROLL, TIME_SCROLL or KEY_SCROLL) that is
    dragged, as large as the part of the whole that is seen
    */
    public PianoRollBox getThumbBox(PianoRollPartKind kind)
    {
        final PianoRollBox bar = getBox(kind, -1);
        switch ( kind ) {
          case MIXER_SCROLL:
            return thumbAcross(bar, mixerScroll, width, getMixerWidth());
          case TIME_SCROLL:
            return thumbAcross(bar, firstSecond * secondWidth, bar.getWidth(), duration * secondWidth);
          default: {
            final double whole = KEY_COUNT * keyHeight;
            final double size = Math.min(bar.getHeight(), Math.max(MINIMUM_THUMB,
                bar.getHeight() * bar.getHeight() / whole));
            final double free = whole - bar.getHeight();
            final double top = free <= 0.0 ? 0.0 : keyScroll / free * (bar.getHeight() - size);
            return new PianoRollBox(bar.getX(), bar.getY() + top, bar.getWidth(), size);
          }
        }
    }

    private static PianoRollBox thumbAcross(PianoRollBox bar, double first, double seen, double whole)
    {
        final double size = Math.min(bar.getWidth(), Math.max(MINIMUM_THUMB, bar.getWidth() * seen /
            Math.max(0.001, whole)));
        final double free = whole - seen;
        final double left = free <= 0.0 ? 0.0 : first / free * (bar.getWidth() - size);
        return new PianoRollBox(bar.getX() + left, bar.getY(), size, bar.getHeight());
    }

    /**
    Puts the first side of the thumb of a scroll bar in a place of the surface
    */
    public void moveThumb(PianoRollPartKind kind, double place)
    {
        final PianoRollBox bar = getBox(kind, -1);
        final PianoRollBox thumb = getThumbBox(kind);
        switch ( kind ) {
          case MIXER_SCROLL:
            setMixerScroll(partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth()) * (getMixerWidth() - width));
            break;
          case TIME_SCROLL:
            setFirstSecond(partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth()) *
                (duration - bar.getWidth() / secondWidth));
            break;
          default:
            setKeyScroll(partOf(place - bar.getY(), bar.getHeight() - thumb.getHeight()) *
                (KEY_COUNT * keyHeight - bar.getHeight()));
            break;
        }
    }

    private static double partOf(double place, double whole)
    {
        return whole <= 0.0 ? 0.0 : Math.max(0.0, Math.min(1.0, place / whole));
    }

    /**
    The value of a slider (VOLUME or PAN), from 0 to 127, for a place of the
    surface
    */
    public int getSliderValueAt(PianoRollPartKind kind, int track, double x)
    {
        final PianoRollBox box = getBox(kind, track);
        return (int)Math.round(127.0 * partOf(x - box.getX(), box.getWidth()));
    }

    /**
    Where a note is drawn, which may be out of the box of the notes
    */
    public PianoRollBox getNoteBox(PianoRollNote note)
    {
        return new PianoRollBox(getXOf(note.getStart()), getYOf(note.getKey()),
            Math.max(2.0, (note.getEnd() - note.getStart()) * secondWidth), keyHeight);
    }

    //= What is under a point ==================================================

    /**
    The part under a point of the surface
    */
    public PianoRollPart findPart(double x, double y)
    {
        if ( getTrackPanelBox().contains(x, y) ) {
            return findTrackButton(x, y);
        }
        if ( getMixerPanelBox().contains(x, y) ) {
            return findMixerPart(x, y);
        }
        for ( int i = 0; i < ROLL_PARTS.length; i++ ) {
            final PianoRollPartKind kind = ROLL_PARTS[i];
            if ( getBox(kind, -1).contains(x, y) ) {
                if ( kind == PianoRollPartKind.NOTES ) {
                    return findNote(x, y);
                }
                return kind == PianoRollPartKind.MARKERS ? findMarker(x) : new PianoRollPart(kind, -1, -1);
            }
        }
        return new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
    }

    private PianoRollPart findTrackButton(double x, double y)
    {
        if ( getBox(PianoRollPartKind.SHOW_ALL, -1).contains(x, y) ) {
            return new PianoRollPart(PianoRollPartKind.SHOW_ALL, -1, -1);
        }
        if ( getBox(PianoRollPartKind.SHOW_NONE, -1).contains(x, y) ) {
            return new PianoRollPart(PianoRollPartKind.SHOW_NONE, -1, -1);
        }
        for ( int i = 0; i < tracks.size(); i++ ) {
            if ( getBox(PianoRollPartKind.TRACK, i).contains(x, y) && !tracks.get(i).isEmpty() ) {
                return new PianoRollPart(PianoRollPartKind.TRACK, i, -1);
            }
        }
        return new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
    }

    private PianoRollPart findMixerPart(double x, double y)
    {
        if ( getBox(PianoRollPartKind.MIXER_SCROLL, -1).contains(x, y) ) {
            return new PianoRollPart(PianoRollPartKind.MIXER_SCROLL, -1, -1);
        }
        for ( int i = 0; i < tracks.size(); i++ ) {
            if ( !getStripBox(i).contains(x, y) ) {
                continue;
            }
            for ( int k = 0; k < STRIP_PARTS.length; k++ ) {
                if ( getBox(STRIP_PARTS[k], i).contains(x, y) ) {
                    return new PianoRollPart(STRIP_PARTS[k], i, -1);
                }
            }
            return new PianoRollPart(PianoRollPartKind.MIXER, i, -1);
        }
        return new PianoRollPart(PianoRollPartKind.MIXER, -1, -1);
    }

    /**
    The note under a point, the one drawn last when there are several; the notes
    thinner than 4 pixels are found from 2 pixels away
    */
    private PianoRollPart findNote(double x, double y)
    {
        final double near = 2.0 / secondWidth;
        final double second = getSecondAt(x);
        final int key = getKeyAt(y);
        for ( int i = tracks.size() - 1; i >= 0; i-- ) {
            final PianoRollTrack track = tracks.get(i);
            if ( !track.isVisible() ) {
                continue;
            }
            for ( int k = track.getNoteCount() - 1; k >= 0; k-- ) {
                final PianoRollNote note = track.getNote(k);
                if ( note.getKey() == key && second >= note.getStart() - near &&
                     second <= Math.max(note.getEnd(), note.getStart() + near) + near ) {
                    return new PianoRollPart(PianoRollPartKind.NOTE, i, k);
                }
            }
        }
        return new PianoRollPart(PianoRollPartKind.NOTES, -1, -1);
    }

    private PianoRollPart findMarker(double x)
    {
        PianoRollPart found = new PianoRollPart(PianoRollPartKind.MARKERS, -1, -1);
        double best = MARKER_REACH;
        for ( int i = 0; i < tracks.size(); i++ ) {
            final PianoRollTrack track = tracks.get(i);
            if ( !track.isVisible() ) {
                continue;
            }
            for ( int k = 0; k < track.getMarkerCount(); k++ ) {
                final double distance = Math.abs(getXOf(track.getMarker(k).getTime()) - x);
                if ( distance < best ) {
                    best = distance;
                    found = new PianoRollPart(PianoRollPartKind.MARKER, i, k);
                }
            }
        }
        return found;
    }

    /**
    What to say about the part under the pointer, or an empty text
    */
    public String describe(PianoRollPart part)
    {
        if ( part.getTrack() < 0 ) {
            return describeButton(part.getKind());
        }
        final PianoRollTrack track = tracks.get(part.getTrack());
        final String label = "channel " + track.getNumber();
        switch ( part.getKind() ) {
          case NOTE: {
            final PianoRollNote note = track.getNote(part.getElement());
            return label + ": " + getKeyName(track, note.getKey()) + ", velocity " + note.getVelocity() + ", at " +
                MediaPlayerBar.formatTime(note.getStart()) + ", for " +
                MediaPlayerBar.formatTime(note.getEnd() - note.getStart());
          }
          case MARKER:
            return track.getMarker(part.getElement()).getText() + ", at " +
                MediaPlayerBar.formatTime(track.getMarker(part.getElement()).getTime());
          case TRACK:
            return (track.isVisible() ? "hide " : "show ") + label + ": " + track.getName();
          case MUTE:
            return "mute " + label;
          case SOLO:
            return "hear only " + label;
          case VOLUME_VALUE:
            return "follow the volume of the music in " + label;
          case PAN_VALUE:
            return "follow the pan of the music in " + label;
          default:
            return label + ": " + track.getName();
        }
    }

    private String describeButton(PianoRollPartKind kind)
    {
        switch ( kind ) {
          case SHOW_ALL:
            return "show every channel of the music";
          case SHOW_NONE:
            return "show no channel";
          case FIT:
            return "show the whole music";
          case FOLLOW:
            return "move the roll with the music while it plays";
          case RULER:
            return "go to a moment of the music";
          case OUTPUT:
            return outputNotice.length() > 0 ? outputNotice : "heard in " + outputName + ": click for another output";
          default:
            return "";
        }
    }

    /**
    The name of a key in a track: the one that the track gives it, or its note
    */
    public static String getKeyName(PianoRollTrack track, int key)
    {
        final String own = track.getKeyName(key);
        return own.length() == 0 ? GeneralMidi.getNoteName(key) : own;
    }
}
