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
  time, the keys of the piano, the notes, the other events beside them, and the
  scroll bars.

The roll has two layouts. In the horizontal one the piano is at the left, the
time goes to the right, and what is heard is under a line that moves over the
notes. In the vertical one the piano is at the bottom and the notes fall to it:
what is heard is always what touches the piano, so the second at that side is
the position of the music, and moving the notes moves the music.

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
    /// The width of the ruler in the vertical layout
    public static final double RULER_WIDTH = 44.0;
    public static final double MARKERS_HEIGHT = 22.0;
    public static final double SCROLL_SIZE = 12.0;
    public static final double PIANO_WIDTH = 48.0;
    /// The width of the keys when they have names of their own
    public static final double NAMED_KEYS_WIDTH = 128.0;
    public static final double GAP = 6.0;
    public static final int KEY_COUNT = 128;
    /// How far the pointer finds a marker, in pixels
    public static final double MARKER_REACH = 4.0;

    private static final int KEYS_OF_OCTAVE = 12;
    /// Where the front of each white key of an octave starts, in keys, and where the octave ends: its back is between
    /// the ones of the black keys, and all the backs have the same width, as in a piano
    private static final double[] WHITE_KEY_STARTS = { 0.0, 5.0 / 3.0, 10.0 / 3.0, 5.0, 6.75, 8.5, 10.25, 12.0 };
    /// The white keys before each key of an octave
    private static final int[] WHITE_KEYS_BEFORE = { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 };
    /// The part of a white key that a black one has along it
    private static final double BLACK_KEY_LENGTH = 0.62;
    private static final double LONGEST_PIANO = 110.0;
    private static final double SHORTEST_PIANO = 40.0;
    /// The part of the roll that the piano takes in the vertical layout, between the two lengths
    private static final double PIANO_PART = 0.28;
    private static final double BUTTON_HEIGHT = 24.0;
    private static final double LAYOUT_BUTTON_WIDTH = 114.0;
    /// The width from which the button of the layout has its name
    private static final double NAMED_LAYOUT_WIDTH = 660.0;
    private static final double SMALL_BUTTON = 18.0;
    private static final double OUTPUT_LEFT = 505.0;
    private static final double OUTPUT_WIDTH = 260.0;
    /// The least width of the text that describes what is under the pointer, beside the output
    private static final double DESCRIPTION_WIDTH = 240.0;
    private static final double SLIDER_LABEL_WIDTH = 30.0;
    private static final double VALUE_WIDTH = 34.0;
    private static final double SLIDER_HEIGHT = 16.0;
    private static final double MINIMUM_THUMB = 24.0;
    private static final double MINIMUM_KEY_SIZE = 3.0;
    private static final double MAXIMUM_KEY_SIZE = 28.0;
    /// The largest key that shows all the ones of the music in the horizontal layout
    private static final double FITTED_KEY_SIZE = 16.0;
    private static final double INITIAL_SECOND_SIZE = 60.0;
    private static final double MAXIMUM_SECOND_SIZE = 3000.0;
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
    /// Whether the notes fall to the piano
    private boolean vertical;
    /// The pixels of a second along the time, and of a key along the piano
    private double secondSize;
    private double keySize;
    /// The second at the first side of the notes (the left one, or the one of the piano when they fall to it), and the
    /// pixels of the keys before their first side (over them the highest keys, or at their left the lowest ones)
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
    private double pointerX;
    private double pointerY;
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
        vertical = false;
        secondSize = INITIAL_SECOND_SIZE;
        keySize = MINIMUM_KEY_SIZE;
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
        pointerX = 0.0;
        pointerY = 0.0;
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
        if ( vertical ) {
            setFirstSecond(position);
        }
        else if ( playing && following ) {
            setFirstSecond(position - FOLLOWED_PLACE * getTimeSpan());
        }
    }

    /**
    Whether the roll moves with what is heard while it plays: in the vertical
    layout it always does
    */
    public boolean isFollowing()
    {
        return vertical || following;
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
    Why the music is not heard in another output, said at its button and where nothing else is said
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
                    revealTime(track.getNote(k).getStart(), track.getNote(k).getEnd());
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
        revealTime(time, time);
    }

    /**
    A note that is seen in part stays where it is
    */
    private void revealTime(double start, double end)
    {
        final double span = getTimeSpan();
        if ( end < firstSecond || start > firstSecond + 0.95 * span ) {
            setFirstSecond(start - 0.5 * span);
        }
    }

    private void revealKey(int key)
    {
        final double first = getKeysBefore(key) * keySize;
        if ( first < keyScroll || first + keySize > keyScroll + getKeysLength() ) {
            setKeyScroll(first - 0.5 * getKeysLength());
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

    /**
    Where the pointer is, for the text beside it
    */
    public void setPointer(double x, double y)
    {
        pointerX = x;
        pointerY = y;
    }

    public double getPointerX()
    {
        return pointerX;
    }

    public double getPointerY()
    {
        return pointerY;
    }

    //= The view ===============================================================

    /**
    Whether the notes fall to the piano, at the bottom of the roll
    */
    public boolean isVertical()
    {
        return vertical;
    }

    /**
    The other layout shows the moment that is heard, and all the keys of the
    music
    */
    public void setVertical(boolean inVertical)
    {
        if ( vertical == inVertical ) {
            return;
        }
        vertical = inVertical;
        setSecondSize(secondSize);
        setFirstSecond(vertical ? position : position - FOLLOWED_PLACE * getTimeSpan());
        if ( framed ) {
            fitKeys();
        }
    }

    /**
    The pixels of the notes along the time and along the keys
    */
    private double getTimeLength()
    {
        return vertical ? getNotesBox().getHeight() : getNotesBox().getWidth();
    }

    private double getKeysLength()
    {
        return vertical ? getNotesBox().getWidth() : getNotesBox().getHeight();
    }

    /**
    The seconds that are seen
    */
    public double getTimeSpan()
    {
        return getTimeLength() / secondSize;
    }

    /**
    The keys before one from the first side of the notes: the higher ones over
    it, or the lower ones at its left
    */
    private int getKeysBefore(int key)
    {
        return vertical ? key : KEY_COUNT - 1 - key;
    }

    /**
    The size of the surface. The first time, the keys take the size that shows
    every one of the music.
    */
    public void reshape(double inWidth, double inHeight)
    {
        width = inWidth;
        height = inHeight;
        if ( !framed && width > 0.0 && height > 0.0 ) {
            framed = true;
            fitKeys();
        }
        setSecondSize(secondSize);
        setFirstSecond(firstSecond);
        setKeySize(keySize);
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

    public double getSecondSize()
    {
        return secondSize;
    }

    public double getKeySize()
    {
        return keySize;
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
        setSecondSize(0.0);
        setFirstSecond(vertical ? position : 0.0);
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
        setKeySize(Math.min(vertical ? MAXIMUM_KEY_SIZE : FITTED_KEY_SIZE, getKeysLength() / (highest - lowest + 3)));
        final double middle = 0.5 * (getKeysBefore(lowest) + getKeysBefore(highest) + 1) * keySize;
        setKeyScroll(middle - 0.5 * getKeysLength());
    }

    /**
    Zooms the time around a second that stays where it is: in the vertical layout,
    the one that is heard
    */
    public void zoomTime(double factor, double around)
    {
        if ( vertical ) {
            setSecondSize(secondSize * factor);
            return;
        }
        final double place = (around - firstSecond) * secondSize;
        setSecondSize(secondSize * factor);
        setFirstSecond(around - place / secondSize);
    }

    /**
    Zooms the keys around a point of the surface that stays where it is
    */
    public void zoomKeys(double factor, double x, double y)
    {
        final double place = vertical ? x - getNotesBox().getX() : y - getNotesBox().getY();
        final double key = (keyScroll + place) / keySize;
        setKeySize(keySize * factor);
        setKeyScroll(key * keySize - place);
    }

    /**
    Moves the notes some pixels, to the right and down
    */
    public void moveNotes(double dx, double dy)
    {
        setFirstSecond(firstSecond + (vertical ? dy : -dx) / secondSize);
        setKeyScroll(keyScroll - (vertical ? dx : dy));
    }

    public void setFirstSecond(double second)
    {
        firstSecond = Math.max(0.0, Math.min(getLastFirstSecond(), second));
    }

    /**
    The last second that the first side of the notes shows: the notes that fall
    go on until the last one is in the piano
    */
    private double getLastFirstSecond()
    {
        return vertical ? duration : duration - getTimeSpan();
    }

    public void setMixerScroll(double pixels)
    {
        mixerScroll = Math.max(0.0, Math.min(getMixerWidth() - width, pixels));
    }

    public void moveMixer(double pixels)
    {
        setMixerScroll(mixerScroll + pixels);
    }

    private void setSecondSize(double pixels)
    {
        final double whole = getTimeLength() / Math.max(0.001, duration);
        secondSize = Math.max(Math.max(0.001, whole), Math.min(MAXIMUM_SECOND_SIZE, pixels));
    }

    private void setKeySize(double pixels)
    {
        keySize = Math.max(Math.max(MINIMUM_KEY_SIZE, getKeysLength() / KEY_COUNT), Math.min(MAXIMUM_KEY_SIZE, pixels));
    }

    private void setKeyScroll(double pixels)
    {
        keyScroll = Math.max(0.0, Math.min(KEY_COUNT * keySize - getKeysLength(), pixels));
    }

    /**
    The place of a second along the time, which is an x, or a y when the notes
    fall, and the second of a point
    */
    public double getPlaceOf(double second)
    {
        return vertical ? getNotesBox().getBottom() - (second - firstSecond) * secondSize :
            getNotesBox().getX() + (second - firstSecond) * secondSize;
    }

    public double getSecondAt(double x, double y)
    {
        return firstSecond + (vertical ? getNotesBox().getBottom() - y : x - getNotesBox().getX()) / secondSize;
    }

    /**
    The rectangle of a time in an area beside the notes or over them, which may be
    out of it
    */
    public PianoRollBox getTimeBox(double start, double size, PianoRollBox area)
    {
        return vertical ? new PianoRollBox(area.getX(), getPlaceOf(start) - size, area.getWidth(), size) :
            new PianoRollBox(getPlaceOf(start), area.getY(), size, area.getHeight());
    }

    /**
    The rectangle of a key in an area beside the notes or over them, which may be
    out of it, and the key of a point
    */
    public PianoRollBox getKeyBox(int key, PianoRollBox area)
    {
        final double before = getKeysBefore(key) * keySize - keyScroll;
        return vertical ? new PianoRollBox(getNotesBox().getX() + before, area.getY(), keySize, area.getHeight()) :
            new PianoRollBox(area.getX(), getNotesBox().getY() + before, area.getWidth(), keySize);
    }

    public int getKeyAt(double x, double y)
    {
        final double place = vertical ? x - getNotesBox().getX() : y - getNotesBox().getY();
        final int before = (int)Math.floor((place + keyScroll) / keySize);
        return vertical ? before : KEY_COUNT - 1 - before;
    }

    /**
    The lowest key and the highest one that are seen
    */
    public int getLowestKey()
    {
        final PianoRollBox notes = getNotesBox();
        return Math.max(0, getKeyAt(notes.getX(), notes.getBottom() - 0.5));
    }

    public int getHighestKey()
    {
        final PianoRollBox notes = getNotesBox();
        return Math.min(KEY_COUNT - 1, getKeyAt(notes.getRight() - 0.5, notes.getY()));
    }

    /**
    A key of the piano of the vertical layout, which may be out of it. The black
    ones are as wide as the notes that fall to them, and are drawn over the
    white ones; the notes of these fall to their part between the black ones.
    */
    public PianoRollBox getPianoKeyBox(int key)
    {
        final PianoRollBox piano = getBox(PianoRollPartKind.KEYS, -1);
        if ( GeneralMidi.isBlackKey(key) ) {
            final PianoRollBox back = getKeyBox(key, piano);
            return new PianoRollBox(back.getX(), back.getY(), back.getWidth(), BLACK_KEY_LENGTH * back.getHeight());
        }
        final int white = WHITE_KEYS_BEFORE[key % KEYS_OF_OCTAVE];
        final double left = getKeyBox(key - key % KEYS_OF_OCTAVE, piano).getX();
        return new PianoRollBox(left + WHITE_KEY_STARTS[white] * keySize, piano.getY(),
            (WHITE_KEY_STARTS[white + 1] - WHITE_KEY_STARTS[white]) * keySize, piano.getHeight());
    }

    /**
    The key of the piano of the vertical layout at a point, or -1
    */
    private int findPianoKey(double x, double y)
    {
        final int back = getKeyAt(x, y);
        int found = -1;
        for ( int key = Math.max(0, back - 1); key <= Math.min(KEY_COUNT - 1, back + 1); key++ ) {
            if ( (found < 0 || GeneralMidi.isBlackKey(key)) && getPianoKeyBox(key).contains(x, y) ) {
                found = key;
            }
        }
        return found;
    }

    //= Where the parts are ====================================================

    private double getTrackButtonWidth()
    {
        final double bar = width - 2.0 * 44.0 - 5.0 * GAP - getLayoutButtonWidth();
        return Math.max(16.0, Math.min(28.0, bar / Math.max(1, tracks.size()) - 3.0));
    }

    /**
    The button of the layout is only its check box in a narrow roll
    */
    private double getLayoutButtonWidth()
    {
        return width < NAMED_LAYOUT_WIDTH ? BUTTON_HEIGHT : LAYOUT_BUTTON_WIDTH;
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
        final double bar = getRollBarBox().getBottom();
        if ( vertical ) {
            final double bottom = height - SCROLL_SIZE - getPianoLength();
            return new PianoRollBox(RULER_WIDTH, bar, Math.max(1.0, width - RULER_WIDTH - MARKERS_HEIGHT - SCROLL_SIZE),
                Math.max(1.0, bottom - bar));
        }
        final double left = getKeysWidth();
        final double top = bar + RULER_HEIGHT;
        return new PianoRollBox(left, top, Math.max(1.0, width - left - SCROLL_SIZE),
            Math.max(1.0, height - top - MARKERS_HEIGHT - SCROLL_SIZE));
    }

    /**
    The length of the white keys of the piano of the vertical layout
    */
    private double getPianoLength()
    {
        return Math.max(SHORTEST_PIANO, Math.min(LONGEST_PIANO,
            PIANO_PART * (height - getRollBarBox().getBottom())));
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
          case VERTICAL_LAYOUT:
            return barButton(0.0, width - GAP - getLayoutButtonWidth(), getLayoutButtonWidth());
          case MIXER:
            return getMixerPanelBox();
          case MIXER_SCROLL:
            return new PianoRollBox(0.0, TRACK_BAR_HEIGHT + STRIP_HEIGHT, width, isMixerScrolled() ? SCROLL_SIZE : 0.0);
          case NOTES:
            return notes;
          case RULER:
          case KEYS:
          case MARKERS:
          case TIME_SCROLL:
          case KEY_SCROLL:
            return vertical ? getPartBesideFallingNotes(kind, notes) : getPartBesideNotes(kind, notes);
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

    private static PianoRollBox getPartBesideNotes(PianoRollPartKind kind, PianoRollBox notes)
    {
        switch ( kind ) {
          case RULER:
            return new PianoRollBox(notes.getX(), notes.getY() - RULER_HEIGHT, notes.getWidth(), RULER_HEIGHT);
          case KEYS:
            return new PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
          case MARKERS:
            return new PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), MARKERS_HEIGHT);
          case TIME_SCROLL:
            return new PianoRollBox(notes.getX(), notes.getBottom() + MARKERS_HEIGHT, notes.getWidth(), SCROLL_SIZE);
          default:
            return new PianoRollBox(notes.getRight(), notes.getY(), SCROLL_SIZE, notes.getHeight());
        }
    }

    private PianoRollBox getPartBesideFallingNotes(PianoRollPartKind kind, PianoRollBox notes)
    {
        switch ( kind ) {
          case RULER:
            return new PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
          case KEYS:
            return new PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), getPianoLength());
          case MARKERS:
            return new PianoRollBox(notes.getRight(), notes.getY(), MARKERS_HEIGHT, notes.getHeight());
          case TIME_SCROLL:
            return new PianoRollBox(notes.getRight() + MARKERS_HEIGHT, notes.getY(), SCROLL_SIZE, notes.getHeight());
          default:
            return new PianoRollBox(notes.getX(), notes.getBottom() + getPianoLength(), notes.getWidth(), SCROLL_SIZE);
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
    Whether a scroll bar (MIXER_SCROLL, TIME_SCROLL or KEY_SCROLL) is moved up and
    down
    */
    public boolean isUpright(PianoRollPartKind kind)
    {
        return vertical ? kind == PianoRollPartKind.TIME_SCROLL : kind == PianoRollPartKind.KEY_SCROLL;
    }

    /**
    The part of a scroll bar that is dragged, as large as the part of the whole
    that is seen. The one of the time goes up with the music when the notes fall.
    */
    public PianoRollBox getThumbBox(PianoRollPartKind kind)
    {
        final PianoRollBox bar = getBox(kind, -1);
        switch ( kind ) {
          case MIXER_SCROLL:
            return thumbOf(bar, false, partOf(mixerScroll, getMixerWidth() - width),
                width / Math.max(0.001, getMixerWidth()));
          case TIME_SCROLL: {
            final double part = partOf(firstSecond, getLastFirstSecond());
            return thumbOf(bar, vertical, vertical ? 1.0 - part : part,
                getTimeSpan() / Math.max(0.001, getLastFirstSecond() + getTimeSpan()));
          }
          default: {
            final double whole = KEY_COUNT * keySize;
            return thumbOf(bar, !vertical, partOf(keyScroll, whole - getKeysLength()), getKeysLength() / whole);
          }
        }
    }

    private static PianoRollBox thumbOf(PianoRollBox bar, boolean upright, double part, double seen)
    {
        final double length = upright ? bar.getHeight() : bar.getWidth();
        final double size = Math.min(length, Math.max(MINIMUM_THUMB, length * seen));
        final double before = part * (length - size);
        return upright ? new PianoRollBox(bar.getX(), bar.getY() + before, bar.getWidth(), size) :
            new PianoRollBox(bar.getX() + before, bar.getY(), size, bar.getHeight());
    }

    /**
    Puts the first side of the thumb of a scroll bar in a place of the surface,
    an x, or a y in the ones that are upright
    */
    public void moveThumb(PianoRollPartKind kind, double place)
    {
        final PianoRollBox bar = getBox(kind, -1);
        final PianoRollBox thumb = getThumbBox(kind);
        final double part = isUpright(kind) ? partOf(place - bar.getY(), bar.getHeight() - thumb.getHeight()) :
            partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth());
        switch ( kind ) {
          case MIXER_SCROLL:
            setMixerScroll(part * (getMixerWidth() - width));
            break;
          case TIME_SCROLL:
            setFirstSecond((vertical ? 1.0 - part : part) * getLastFirstSecond());
            break;
          default:
            setKeyScroll(part * (KEY_COUNT * keySize - getKeysLength()));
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
        return getTimeBox(note.getStart(), Math.max(2.0, (note.getEnd() - note.getStart()) * secondSize),
            getKeyBox(note.getKey(), getNotesBox()));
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
                if ( kind == PianoRollPartKind.MARKERS ) {
                    return findMarker(vertical ? y : x);
                }
                return new PianoRollPart(kind, -1,
                    vertical && kind == PianoRollPartKind.KEYS ? findPianoKey(x, y) : -1);
            }
        }
        return new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
    }

    private PianoRollPart findTrackButton(double x, double y)
    {
        if ( getBox(PianoRollPartKind.VERTICAL_LAYOUT, -1).contains(x, y) ) {
            return new PianoRollPart(PianoRollPartKind.VERTICAL_LAYOUT, -1, -1);
        }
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
        final double near = 2.0 / secondSize;
        final double second = getSecondAt(x, y);
        final int key = getKeyAt(x, y);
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

    /**
    @param place along the time, as the one of `getPlaceOf`
    */
    private PianoRollPart findMarker(double place)
    {
        PianoRollPart found = new PianoRollPart(PianoRollPartKind.MARKERS, -1, -1);
        double best = MARKER_REACH;
        for ( int i = 0; i < tracks.size(); i++ ) {
            final PianoRollTrack track = tracks.get(i);
            if ( !track.isVisible() ) {
                continue;
            }
            for ( int k = 0; k < track.getMarkerCount(); k++ ) {
                final double distance = Math.abs(getPlaceOf(track.getMarker(k).getTime()) - place);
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
            return vertical ? "the notes that fall always follow the music" :
                "move the roll with the music while it plays";
          case VERTICAL_LAYOUT:
            return vertical ? "show the piano at the left" : "show the notes falling to the piano";
          case RULER:
            return "go to a moment of the music";
          case OUTPUT:
            return outputNotice.length() > 0 ? outputNotice : "heard in " + outputName + ": click for another output";
          default:
            return outputNotice;
        }
    }

    /**
    The text beside the pointer: in the vertical layout, where the keys have no
    names, the name of the key of the note or of the piano under it, or else an
    empty text
    */
    public String getPointerText()
    {
        if ( vertical && hovered.getKind() == PianoRollPartKind.NOTE ) {
            final PianoRollTrack track = tracks.get(hovered.getTrack());
            return getKeyName(track, track.getNote(hovered.getElement()).getKey());
        }
        if ( !vertical || hovered.getKind() != PianoRollPartKind.KEYS || hovered.getElement() < 0 ) {
            return "";
        }
        final String note = GeneralMidi.getNoteName(hovered.getElement());
        final String own = getOwnKeyName(hovered.getElement());
        return own.length() == 0 ? note : note + ": " + own;
    }

    /**
    The name that the first visible track with names of its own gives to a key, or
    an empty text
    */
    public String getOwnKeyName(int key)
    {
        for ( int i = 0; i < tracks.size(); i++ ) {
            if ( tracks.get(i).isVisible() && tracks.get(i).hasKeyNames() ) {
                return tracks.get(i).getKeyName(key);
            }
        }
        return "";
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
