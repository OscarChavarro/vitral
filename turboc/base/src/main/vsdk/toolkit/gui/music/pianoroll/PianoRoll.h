#ifndef __VSDK_PIANO_ROLL__
#define __VSDK_PIANO_ROLL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPart.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"

class PianoRollBox;
class PianoRollNote;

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

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRoll`.
C++ port note: the roll keeps copies of its tracks.
*/
class PianoRoll
{
  public:
    static const double TRACK_BAR_HEIGHT;
    static const double STRIP_HEIGHT;
    static const double STRIP_MINIMUM_WIDTH;
    static const double STRIP_MAXIMUM_WIDTH;
    static const double ROLL_BAR_HEIGHT;
    static const double RULER_HEIGHT;
    /// The width of the ruler in the vertical layout
    static const double RULER_WIDTH;
    static const double MARKERS_HEIGHT;
    static const double SCROLL_SIZE;
    static const double PIANO_WIDTH;
    /// The width of the keys when they have names of their own
    static const double NAMED_KEYS_WIDTH;
    static const double GAP;
    enum { KEY_COUNT = 128 };
    /// How far the pointer finds a marker, in pixels
    static const double MARKER_REACH;

  private:
    ArrayList<PianoRollTrack> tracks;
    double duration;
    String title;
    double width;
    double height;
    /// Whether the notes fall to the piano
    BOOLEAN vertical;
    /// The pixels of a second along the time, and of a key along the piano
    double secondSize;
    double keySize;
    /// The second at the first side of the notes (the left one, or the one of the piano when they fall to it), and the
    /// pixels of the keys before their first side (over them the highest keys, or at their left the lowest ones)
    double firstSecond;
    double keyScroll;
    double mixerScroll;
    double position;
    BOOLEAN playing;
    BOOLEAN paused;
    BOOLEAN following;
    BOOLEAN framed;
    /// The event shown as selected, or -1
    long selectedEvent;
    PianoRollPart hovered;
    double pointerX;
    double pointerY;
    /// Where the music is heard, empty when it is only seen, and why it is not heard elsewhere
    String outputName;
    String outputNotice;

    /**
    A note that is seen in part stays where it is
    */
    void revealTime(double start, double end);

    void revealKey(int key);

    /**
    The pixels of the notes along the time and along the keys
    */
    double getTimeLength() const;

    double getKeysLength() const;

    /**
    The keys before one from the first side of the notes: the higher ones over
    it, or the lower ones at its left
    */
    int getKeysBefore(int key) const;

    void fitKeys();

    /**
    The last second that the first side of the notes shows: the notes that fall
    go on until the last one is in the piano
    */
    double getLastFirstSecond() const;

    void setSecondSize(double pixels);

    void setKeySize(double pixels);

    void setKeyScroll(double pixels);

    /**
    The key of the piano of the vertical layout at a point, or -1
    */
    int findPianoKey(double x, double y) const;

    //= Where the parts are ====================================================
    double getTrackButtonWidth() const;

    /**
    The button of the layout is only its check box in a narrow roll
    */
    double getLayoutButtonWidth() const;

    double getStripWidth() const;

    double getMixerWidth() const;

    BOOLEAN isMixerScrolled() const;

    BOOLEAN isRollBarFolded() const;

    double getKeysWidth() const;

    /**
    The length of the white keys of the piano of the vertical layout
    */
    double getPianoLength() const;

    static PianoRollBox getPartBesideNotes(PianoRollPartKind kind, const PianoRollBox &notes);

    PianoRollBox getPartBesideFallingNotes(PianoRollPartKind kind, const PianoRollBox &notes) const;

    static PianoRollBox barButton(double top, double x, double buttonWidth);

    PianoRollBox getRollButtonBox(PianoRollPartKind kind, double top) const;

    static PianoRollBox getStripPartBox(PianoRollPartKind kind, const PianoRollBox &strip);

    static PianoRollBox thumbOf(const PianoRollBox &bar, BOOLEAN upright, double part, double seen);

    static double partOf(double place, double whole);

    PianoRollPart findTrackButton(double x, double y) const;

    PianoRollPart findMixerPart(double x, double y) const;

    /**
    The note under a point, the one drawn last when there are several; the notes
    thinner than 4 pixels are found from 2 pixels away
    */
    PianoRollPart findNote(double x, double y) const;

    /**
    @param place along the time, as the one of `getPlaceOf`
    */
    PianoRollPart findMarker(double place) const;

    String describeButton(PianoRollPartKind kind) const;

  public:
    /**
    @param firstHue the hue of the first track, in degrees: a random one gives
    different colors each time
    */
    PianoRoll(const ArrayList<PianoRollTrack> &inTracks, double inDuration, const String &inTitle, double firstHue);

    //= What it shows ==========================================================
    long getTrackCount() const;

    const PianoRollTrack &getTrack(long index) const;

    PianoRollTrack &getTrack(long index);

    /**
    The seconds of the music
    */
    double getDuration() const;

    const String &getTitle() const;

    /**
    The second that is heard, or where the music starts when it is played
    */
    double getPosition() const;

    /**
    Whether the music plays, and whether it waits where it was paused
    */
    BOOLEAN isPlaying() const;

    BOOLEAN isPaused() const;

    /**
    Takes the state of what plays the music; the view goes with it when it
    follows it
    */
    void setPlayback(double inPosition, BOOLEAN inPlaying, BOOLEAN inPaused);

    /**
    Whether the roll moves with what is heard while it plays: in the vertical
    layout it always does
    */
    BOOLEAN isFollowing() const;

    void setFollowing(BOOLEAN inFollowing);

    /**
    The name of the output where the music is heard, or an empty text when it is
    only seen
    */
    const String &getOutputName() const;

    void setOutputName(const String &name);

    /**
    Why the music is not heard in another output, said at its button and where nothing else is said
    */
    void setOutputNotice(const String &notice);

    long getSelectedEvent() const;

    /**
    Selects the note or the marker of an event, and brings it to the view when it
    is out of it; -1 selects nothing
    */
    void selectEvent(long event);

    /**
    Brings a second to the view when it is out of it
    */
    void reveal(double time);

    /**
    Whether a track is heard: it is not muted, and no other one is alone
    */
    BOOLEAN isAudible(long index) const;

    /**
    Shows every track that the music uses, or none
    */
    void showAll(BOOLEAN visible);

    const PianoRollPart &getHovered() const;

    void setHovered(const PianoRollPart &part);

    /**
    Where the pointer is, for the text beside it
    */
    void setPointer(double x, double y);

    double getPointerX() const;

    double getPointerY() const;

    //= The view ===============================================================
    /**
    Whether the notes fall to the piano, at the bottom of the roll
    */
    BOOLEAN isVertical() const;

    /**
    The other layout shows the moment that is heard, and all the keys of the
    music
    */
    void setVertical(BOOLEAN inVertical);

    /**
    The seconds that are seen
    */
    double getTimeSpan() const;

    /**
    The size of the surface. The first time, the keys take the size that shows
    every one of the music.
    */
    void reshape(double inWidth, double inHeight);

    double getWidth() const;

    double getHeight() const;

    double getSecondSize() const;

    double getKeySize() const;

    double getFirstSecond() const;

    /**
    Shows the whole music: all of its time and all of its keys
    */
    void fit();

    /**
    Zooms the time around a second that stays where it is: in the vertical layout,
    the one that is heard
    */
    void zoomTime(double factor, double around);

    /**
    Zooms the keys around a point of the surface that stays where it is
    */
    void zoomKeys(double factor, double x, double y);

    /**
    Moves the notes some pixels, to the right and down
    */
    void moveNotes(double dx, double dy);

    void setFirstSecond(double second);

    void setMixerScroll(double pixels);

    void moveMixer(double pixels);

    /**
    The place of a second along the time, which is an x, or a y when the notes
    fall, and the second of a point
    */
    double getPlaceOf(double second) const;

    double getSecondAt(double x, double y) const;

    /**
    The rectangle of a time in an area beside the notes or over them, which may be
    out of it
    */
    PianoRollBox getTimeBox(double start, double size, const PianoRollBox &area) const;

    /**
    The rectangle of a key in an area beside the notes or over them, which may be
    out of it, and the key of a point
    */
    PianoRollBox getKeyBox(int key, const PianoRollBox &area) const;

    int getKeyAt(double x, double y) const;

    /**
    The lowest key and the highest one that are seen
    */
    int getLowestKey() const;

    int getHighestKey() const;

    /**
    A key of the piano of the vertical layout, which may be out of it. The black
    ones are as wide as the notes that fall to them, and are drawn over the
    white ones; the notes of these fall to their part between the black ones.
    */
    PianoRollBox getPianoKeyBox(int key) const;

    /**
    The tracks that the mixer shows: the ones that the music uses
    */
    long getStripCount() const;

    /**
    The panel of the tracks, the one of the mixer and the one of the roll
    */
    PianoRollBox getTrackPanelBox() const;

    PianoRollBox getMixerPanelBox() const;

    /**
    The bar of the roll has a second row, with the output and the description, when they do not fit in the first one
    */
    PianoRollBox getRollBarBox() const;

    /**
    The strip of the mixer of a track, which may be out of the surface; it has no
    width for a track that the music does not use
    */
    PianoRollBox getStripBox(int track) const;

    /**
    Whether the visible tracks have keys with names of their own
    */
    BOOLEAN hasNamedKeys() const;

    PianoRollBox getNotesBox() const;

    /**
    The box of a part that is always in the same place, or of a part of a track
    @param track the index of the track for the parts of one, or -1
    */
    PianoRollBox getBox(PianoRollPartKind kind, int track) const;

    /**
    Whether a scroll bar (MIXER_SCROLL, TIME_SCROLL or KEY_SCROLL) is moved up and
    down
    */
    BOOLEAN isUpright(PianoRollPartKind kind) const;

    /**
    The part of a scroll bar that is dragged, as large as the part of the whole
    that is seen. The one of the time goes up with the music when the notes fall.
    */
    PianoRollBox getThumbBox(PianoRollPartKind kind) const;

    /**
    Puts the first side of the thumb of a scroll bar in a place of the surface,
    an x, or a y in the ones that are upright
    */
    void moveThumb(PianoRollPartKind kind, double place);

    /**
    The value of a slider (VOLUME or PAN), from 0 to 127, for a place of the
    surface
    */
    int getSliderValueAt(PianoRollPartKind kind, int track, double x) const;

    /**
    Where a note is drawn, which may be out of the box of the notes
    */
    PianoRollBox getNoteBox(const PianoRollNote &note) const;

    //= What is under a point ==================================================
    /**
    The part under a point of the surface
    */
    PianoRollPart findPart(double x, double y) const;

    /**
    What to say about the part under the pointer, or an empty text
    */
    String describe(const PianoRollPart &part) const;

    /**
    The text beside the pointer: in the vertical layout, where the keys have no
    names, the name of the key of the note or of the piano under it, or else an
    empty text
    */
    String getPointerText() const;

    /**
    The name that the first visible track with names of its own gives to a key, or
    an empty text
    */
    String getOwnKeyName(int key) const;

    /**
    The name of a key in a track: the one that the track gives it, or its note
    */
    static String getKeyName(const PianoRollTrack &track, int key);
};

inline double PianoRoll::getDuration() const
{
    return duration;
}

inline const String &PianoRoll::getTitle() const
{
    return title;
}

inline double PianoRoll::getPosition() const
{
    return position;
}

inline BOOLEAN PianoRoll::isPlaying() const
{
    return playing;
}

inline BOOLEAN PianoRoll::isPaused() const
{
    return paused;
}

inline const String &PianoRoll::getOutputName() const
{
    return outputName;
}

inline long PianoRoll::getSelectedEvent() const
{
    return selectedEvent;
}

inline const PianoRollPart &PianoRoll::getHovered() const
{
    return hovered;
}

inline double PianoRoll::getPointerX() const
{
    return pointerX;
}

inline double PianoRoll::getPointerY() const
{
    return pointerY;
}

inline BOOLEAN PianoRoll::isVertical() const
{
    return vertical;
}

inline double PianoRoll::getWidth() const
{
    return width;
}

inline double PianoRoll::getHeight() const
{
    return height;
}

inline double PianoRoll::getSecondSize() const
{
    return secondSize;
}

inline double PianoRoll::getKeySize() const
{
    return keySize;
}

inline double PianoRoll::getFirstSecond() const
{
    return firstSecond;
}

#endif
