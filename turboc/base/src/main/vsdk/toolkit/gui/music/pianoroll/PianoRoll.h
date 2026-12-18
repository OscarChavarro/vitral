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
  time, the keys of the piano at the left, the notes, the other events under
  them, and the scroll bars.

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
    /// The pixels of a second and of a key
    double secondWidth;
    double keyHeight;
    /// The second at the left side of the notes, and the pixels over their upper side from the highest key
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
    /// Where the music is heard, empty when it is only seen, and why it is not heard elsewhere
    String outputName;
    String outputNotice;

    void revealKey(int key);

    void fitKeys();

    void setSecondWidth(double pixels);

    void setKeyHeight(double pixels);

    void setKeyScroll(double pixels);

    //= Where the parts are ====================================================
    double getTrackButtonWidth() const;

    double getStripWidth() const;

    double getMixerWidth() const;

    BOOLEAN isMixerScrolled() const;

    BOOLEAN isRollBarFolded() const;

    double getKeysWidth() const;

    static PianoRollBox barButton(double top, double x, double buttonWidth);

    PianoRollBox getRollButtonBox(PianoRollPartKind kind, double top) const;

    static PianoRollBox getStripPartBox(PianoRollPartKind kind, const PianoRollBox &strip);

    static PianoRollBox thumbAcross(const PianoRollBox &bar, double first, double seen, double whole);

    static double partOf(double place, double whole);

    PianoRollPart findTrackButton(double x, double y) const;

    PianoRollPart findMixerPart(double x, double y) const;

    /**
    The note under a point, the one drawn last when there are several; the notes
    thinner than 4 pixels are found from 2 pixels away
    */
    PianoRollPart findNote(double x, double y) const;

    PianoRollPart findMarker(double x) const;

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
    Whether the roll moves with what is heard while it plays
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
    Why the music is not heard in another output, said at its button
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

    //= The view ===============================================================
    /**
    The size of the surface. The first time, the rows take the height that shows
    every key of the music.
    */
    void reshape(double inWidth, double inHeight);

    double getWidth() const;

    double getHeight() const;

    double getSecondWidth() const;

    double getKeyHeight() const;

    double getFirstSecond() const;

    /**
    Shows the whole music: all of its time and all of its keys
    */
    void fit();

    /**
    Zooms the time around a second that stays where it is
    */
    void zoomTime(double factor, double around);

    /**
    Zooms the keys around a point of the surface that stays where it is
    */
    void zoomKeys(double factor, double y);

    /**
    Moves the notes some pixels, to the right and down
    */
    void moveNotes(double dx, double dy);

    void setFirstSecond(double second);

    void setMixerScroll(double pixels);

    void moveMixer(double pixels);

    /**
    The horizontal place of a second, and the second of a place
    */
    double getXOf(double second) const;

    double getSecondAt(double x) const;

    /**
    The upper side of the row of a key, and the key of a place
    */
    double getYOf(int key) const;

    int getKeyAt(double y) const;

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
    The part of a scroll bar (MIXER_SCROLL, TIME_SCROLL or KEY_SCROLL) that is
    dragged, as large as the part of the whole that is seen
    */
    PianoRollBox getThumbBox(PianoRollPartKind kind) const;

    /**
    Puts the first side of the thumb of a scroll bar in a place of the surface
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

inline BOOLEAN PianoRoll::isFollowing() const
{
    return following;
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

inline double PianoRoll::getWidth() const
{
    return width;
}

inline double PianoRoll::getHeight() const
{
    return height;
}

inline double PianoRoll::getSecondWidth() const
{
    return secondWidth;
}

inline double PianoRoll::getKeyHeight() const
{
    return keyHeight;
}

inline double PianoRoll::getFirstSecond() const
{
    return firstSecond;
}

#endif
