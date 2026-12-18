#ifndef __VSDK_PIANO_ROLL_CONTROLLER__
#define __VSDK_PIANO_ROLL_CONTROLLER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/Controller.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRoll.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPart.h"
#include "vsdk/toolkit/media/music/MidiOutput.h"

class KeyEvent;
class MidiPlayer;
class MouseEvent;
class PianoRollListener;

/**
Joins a `PianoRoll` with the `MidiPlayer` that plays its music, whose channels
are the tracks of the roll: it takes the mouse and the keyboard events of the
toolkit, in pixels of the surface, and shows, mixes, plays, zooms or scrolls as
the part that they touch. The program that has the surface only converts its
events, and draws the roll when a method gives true.

Dragging the notes moves them, and the wheel zooms the time around the pointer
(the keys, with the control key or over the piano; elsewhere it scrolls). The
space bar plays and pauses, Home stops at the start, the left and right arrows
go a second back and forward, the up and down ones move the keys, and the minus
and equals keys zoom.

Before each frame, `update` takes the position of the player to the roll, and
while `isAnimated` is true there is another frame to draw.

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollController`.
C++ port note: the roll, the player (which may be null, for a music that is
only seen), the outputs and the listener are not owned.
*/
class PianoRollController : public Controller
{
  public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    /// How far the pointer goes between its press and its release in a click, in pixels
    static const double CLICK_DISTANCE;

  private:
    PianoRoll &roll;
    MidiPlayer *player;
    ArrayList<MidiOutput *> outputs;
    int selectedOutput;
    PianoRollListener *listener;
    PianoRollPart pressed;
    double pressX;
    double pressY;
    double lastX;
    double lastY;
    /// From the first side of the thumb pressed to the pointer
    double grip;
    BOOLEAN moved;
    BOOLEAN resumeAfterSeek;

    void selectNextOutput();

    void stop();

    void seek(double second);

    /**
    The thumb is taken where it is pressed; a press out of it brings its middle
    to the pointer
    */
    void takeThumb(double x, double y);

    void moveSlider(double x);

    void setVolume(int track, int value);

    void setPan(int track, int value);

    void stopFollowing();

    /**
    The notes move once the pointer is far from where it was pressed: before, it
    may be a click
    */
    void dragNotes(double x, double y, double dx, double dy);

    void click(const PianoRollPart &part);

    void clickTrack(const PianoRollPart &part);

    /**
    The player hears the tracks that the mute and the solo of all of them leave
    */
    void mix();

    void pick(long event);

    /**
    The buttons zoom around what is heard when it is seen, or around the middle
    of the notes
    */
    void zoomTime(double factor);

    void zoomKeys(double factor);

    void scrollSideways(double pixels);

  public:
    /**
    @param inPlayer plays the music of the roll, or null for a music that is
    only seen
    */
    PianoRollController(PianoRoll &inRoll, MidiPlayer *inPlayer);

    PianoRoll &getRoll() const;

    void setListener(PianoRollListener *inListener);

    /**
    Where the player may be heard. The output selected goes on when there is
    another one with its name, and if not, the first one is selected.
    */
    void setOutputs(const ArrayList<MidiOutput *> &inOutputs);

    /**
    The index of the first output with a name, or -1
    */
    int findOutput(const String &name) const;

    long getOutputCount() const;

    int getSelectedOutput() const;

    void selectOutput(long index);

    /**
    The outputs that the listener was asked for are not available
    */
    void refuseOutputs(const String &reason);

    /**
    Takes the position and the state of the player to the roll
    */
    void update();

    /**
    Whether the roll changes by itself
    */
    BOOLEAN isAnimated() const;

    void dispose();

    /**
    Plays, or pauses what plays
    */
    void playOrPause();

    BOOLEAN processMousePressedEvent(const MouseEvent &e);

    BOOLEAN processMouseDraggedEvent(const MouseEvent &e);

    BOOLEAN processMouseReleasedEvent(const MouseEvent &e);

    BOOLEAN processMouseMovedEvent(const MouseEvent &e);

    /**
    The clicks of the event are positive towards the user
    */
    BOOLEAN processMouseWheelEvent(const MouseEvent &e);

    /**
    The sideways wheel, or two fingers on a touchpad: the mixer or the notes, as
    the pointer is over one or the others
    @param pixels positive to the right
    */
    BOOLEAN processSidewaysWheel(double y, double pixels);

    BOOLEAN processKeyPressedEvent(const KeyEvent &e);
};

inline PianoRoll &PianoRollController::getRoll() const
{
    return roll;
}

inline int PianoRollController::getSelectedOutput() const
{
    return selectedOutput;
}

#endif
