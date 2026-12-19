#ifndef __VSDK_FM_INSTR_VIEW_CTRL__
#define __VSDK_FM_INSTR_VIEW_CTRL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/Controller.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPart.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class FmInstrumentPart;
class FmInstrumentView;
class FmInstrumentViewListener;
class KeyEvent;
class MidiLiveEngine;
class MouseEvent;

/**
Joins an `FmInstrumentView` with the `MidiLiveEngine` that plays its notes: it takes the mouse and the keyboard events
of the toolkit, in pixels of the surface, and plays, chooses or scrolls as the part that they touch. The program that
has the surface only converts its events, and draws the view when a method gives TRUE.

A key of the piano sounds while the pointer presses it, and dragging the pointer goes over the keys. The keyboard of the
computer plays two octaves (`PianoTypingKeys`); the left and right arrows move them an octave, and the up and down ones
go to the instrument before and to the next one.

Before each frame, `update` takes the moment of the note and the wave of what is heard to the view, and while
`isAnimated` is TRUE there is another frame to draw.

C++ port of Java's `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentViewController`.
C++ port note: the view, the engine (which may be null, for a view that is only seen) and the listener are not
owned.
*/
class FmInstrumentViewController : public Controller
{
  public:
    static const Class CLASS;
    virtual const Class *getClass() const;

  private:
    FmInstrumentView &view;
    MidiLiveEngine *engine;
    FmInstrumentViewListener *listener;
    FmInstrumentViewPart pressed;
    /// The key of the piano under the pointer that presses it, or -1
    int pointedKey;
    /// The key of the piano that each key of the keyboard of the computer plays, or -1
    ArrayList<int> typedKeys;
    /// The channel where each key was played, which the release needs
    int channels[GeneralMidi::KEYS];
    double grip;
    double lastSecond;
    double secondsSincePress;
    BOOLEAN heard;

    //= The notes ==============================================================
    void pressKey(int key);

    void releaseKey(int key);

    //= The instrument =========================================================
    /**
    Shows an instrument, or a part of it, and tells the listener
    */
    void pick(int instrument, const FmInstrumentPart &part);

    void pickNeighbor(int distance);

    void click(const FmInstrumentViewPart &part);

  public:
    /**
    @param inEngine plays the notes, with a synthesizer of the bank of the view, or null for a view that is only seen
    */
    FmInstrumentViewController(FmInstrumentView &inView, MidiLiveEngine *inEngine);

    FmInstrumentView &getView() const;

    void setListener(FmInstrumentViewListener *inListener);

    /**
    Takes the view to a moment
    @param second the one of any clock that goes on
    */
    void update(double second);

    /**
    Whether the view changes by itself
    */
    BOOLEAN isAnimated() const;

    void dispose();

    /**
    Releases every key, as when the surface does not receive the keyboard any more
    */
    BOOLEAN releaseKeys();

    //= The events =============================================================
    BOOLEAN processMousePressedEvent(const MouseEvent &e);

    BOOLEAN processMouseDraggedEvent(const MouseEvent &e);

    BOOLEAN processMouseReleasedEvent(const MouseEvent &e);

    BOOLEAN processMouseMovedEvent(const MouseEvent &e);

    /**
    The clicks of the event are positive towards the user
    */
    BOOLEAN processMouseWheelEvent(const MouseEvent &e);

    /**
    A key that is held may come many times: only the first one plays
    */
    BOOLEAN processKeyPressedEvent(const KeyEvent &e);

    BOOLEAN processKeyReleasedEvent(const KeyEvent &e);
};

inline FmInstrumentView &FmInstrumentViewController::getView() const
{
    return view;
}

#endif
