package vsdk.toolkit.gui.music;

import vsdk.toolkit.gui.Controller;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.gui.music.pianoroll.PianoRollBox;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiLiveEngine;

/**
Joins an `InstrumentView` with the `MidiLiveEngine` that plays its notes: it takes the mouse and the keyboard events
of the toolkit, in pixels of the surface, and plays, chooses or scrolls as the part that they touch. The program that
has the surface only converts its events, and draws the view when a method gives true.

A key of the piano sounds while the pointer presses it, and dragging the pointer goes over the keys. The keyboard of the
computer plays two octaves (`PianoTypingKeys`); the left and right arrows move them an octave, and the up and down ones
go to the instrument before and to the next one.

Before each frame, `update` takes the moment of the note and the wave of what is heard to the view, and while
`isAnimated` is true there is another frame to draw.
*/
public class InstrumentViewController extends Controller
{
    private static final int VELOCITY = 110;
    private static final int PROGRAM_CHANNEL = 0;
    /// The rows of the list that a click of the wheel moves
    private static final int WHEEL_ROWS = 3;
    /// The highest sample of a silence
    private static final double SILENT_SAMPLE = 0.0005;
    /// The seconds after a press in which its sound may be on its way
    private static final double LATENCY = 0.5;

    private final InstrumentView view;
    /// BORROW: engine of the caller, may be null; must outlive this controller.
    private final MidiLiveEngine engineRef;
    /// BORROW: listener of the caller, may be null; must outlive this controller or be replaced
    /// before.
    private InstrumentViewListener listenerRef;
    private InstrumentViewPart pressed;
    /// The key of the piano under the pointer that presses it, or -1
    private int pointedKey;
    /// The key of the piano that each key of the keyboard of the computer plays, or -1
    private final int[] typedKeys;
    /// The channel where each key was played, which the release needs
    private final int[] channels;
    private double grip;
    private double lastSecond;
    private double secondsSincePress;
    private boolean heard;

    /**
    @param inEngineRef plays the notes, with a synthesizer that has the instruments of the view, or null for a view that is
    only seen
    */
    /// BORROW: `inEngineRef`: kept in attribute `engineRef` (see its owner).
    public InstrumentViewController(InstrumentView inView, MidiLiveEngine inEngineRef)
    {
        view = inView;
        engineRef = inEngineRef;
        listenerRef = null;
        pressed = InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        pointedKey = -1;
        typedKeys = new int[PianoTypingKeys.getSemitoneCount()];
        for ( int i = 0; i < typedKeys.length; i++ ) {
            typedKeys[i] = -1;
        }
        channels = new int[GeneralMidi.KEYS];
        grip = 0.0;
        lastSecond = -1.0;
        secondsSincePress = LATENCY;
        heard = false;
    }

    public InstrumentView getView()
    {
        return view;
    }

    /// BORROW: `inListenerRef`: kept in attribute `listenerRef` (see its owner).
    public void setListener(InstrumentViewListener inListenerRef)
    {
        listenerRef = inListenerRef;
    }

    /**
    Takes the view to a moment
    @param second the one of any clock that goes on
    */
    public void update(double second)
    {
        final double passed = lastSecond < 0.0 ? 0.0 : Math.max(0.0, second - lastSecond);
        lastSecond = second;
        secondsSincePress += passed;
        view.advanceMonitor(passed);
        heard = false;
        if ( engineRef == null ) {
            return;
        }
        /// BORROW: result of `InstrumentView.getWave`; valid in this method.
        final double[] waveRef = view.getWave();
        engineRef.readWave(waveRef);
        view.setWaveRate(engineRef.getSampleRate());
        for ( int i = 0; i < waveRef.length; i++ ) {
            heard = heard || Math.abs(waveRef[i]) > SILENT_SAMPLE;
        }
    }

    /**
    Whether the view changes by itself
    */
    public boolean isAnimated()
    {
        return heard || view.isMonitorActive() || secondsSincePress < LATENCY;
    }

    public void dispose()
    {
        if ( engineRef != null ) {
            engineRef.stop();
        }
    }

    //= The notes ==============================================================

    private void pressKey(int key)
    {
        if ( !view.hasSound(key) || view.isSounding(key) ) {
            return;
        }
        if ( !isAnimated() ) {
            // The clock was not read while nothing moved
            lastSecond = -1.0;
        }
        view.pressKey(key);
        secondsSincePress = 0.0;
        channels[key] = view.isPercussion() ? GeneralMidi.PERCUSSION_CHANNEL : PROGRAM_CHANNEL;
        if ( engineRef == null ) {
            return;
        }
        if ( !view.isPercussion() ) {
            engineRef.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, PROGRAM_CHANNEL,
                view.getInstrumentIndex(), 0));
        }
        engineRef.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, channels[key], key, VELOCITY));
    }

    private void releaseKey(int key)
    {
        if ( key < 0 || !view.isSounding(key) ) {
            return;
        }
        view.releaseKey(key);
        if ( engineRef != null ) {
            engineRef.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, channels[key], key, 0));
        }
    }

    /**
    Releases every key, as when the surface does not receive the keyboard any more
    */
    public boolean releaseKeys()
    {
        boolean released = false;
        for ( int key = 0; key < GeneralMidi.KEYS; key++ ) {
            released = released || view.isSounding(key);
            releaseKey(key);
        }
        for ( int i = 0; i < typedKeys.length; i++ ) {
            typedKeys[i] = -1;
        }
        pointedKey = -1;
        return released;
    }

    //= The instrument =========================================================

    /**
    Shows an instrument, or a part of it, and tells the listener
    */
    private void pick(int instrument, int element)
    {
        if ( instrument < 0 || instrument >= view.getInstrumentCount() ) {
            return;
        }
        view.selectElement(instrument, element);
        if ( listenerRef != null ) {
            listenerRef.instrumentPartPicked(instrument, element);
        }
    }

    private void pickNeighbor(int distance)
    {
        final int row = view.getInstrumentIndex() - view.getListStart() + distance;
        if ( row >= 0 && row < view.getListSize() ) {
            pick(view.getListStart() + row, InstrumentView.WHOLE_INSTRUMENT);
        }
    }

    //= The events =============================================================

    public boolean processMousePressedEvent(MouseEvent e)
    {
        if ( e.getButton() != MouseEvent.BUTTON1 ) {
            return false;
        }
        pressed = view.findPart(e.getX(), e.getY());
        if ( pressed.getKind() == InstrumentViewPartKind.KEY ) {
            pointedKey = pressed.getIndex();
            pressKey(pointedKey);
        }
        else if ( pressed.getKind() == InstrumentViewPartKind.LIST_SCROLL ) {
            // The thumb is taken where it is pressed; a press out of it brings its middle to the pointer
            final PianoRollBox thumb = view.getListThumbBox();
            grip = thumb.contains(e.getX(), e.getY()) ? e.getY() - thumb.getY() : 0.5 * thumb.getHeight();
            view.moveListThumb(e.getY() - grip);
        }
        return true;
    }

    public boolean processMouseDraggedEvent(MouseEvent e)
    {
        if ( pressed.getKind() == InstrumentViewPartKind.LIST_SCROLL ) {
            view.moveListThumb(e.getY() - grip);
            return true;
        }
        if ( pressed.getKind() != InstrumentViewPartKind.KEY ) {
            return false;
        }
        final InstrumentViewPart part = view.findPart(e.getX(), e.getY());
        final int key = part.getKind() == InstrumentViewPartKind.KEY ? part.getIndex() : -1;
        if ( key == pointedKey ) {
            return false;
        }
        releaseKey(pointedKey);
        pointedKey = key;
        pressKey(key);
        view.setHovered(part);
        return true;
    }

    public boolean processMouseReleasedEvent(MouseEvent e)
    {
        final InstrumentViewPart part = pressed;
        pressed = InstrumentViewPart.of(InstrumentViewPartKind.NONE, -1);
        if ( part.getKind() == InstrumentViewPartKind.KEY ) {
            releaseKey(pointedKey);
            pointedKey = -1;
            return true;
        }
        if ( part.getKind() == InstrumentViewPartKind.NONE || !view.findPart(e.getX(), e.getY()).isSameAs(part) ) {
            return false;
        }
        click(part);
        return true;
    }

    private void click(InstrumentViewPart part)
    {
        switch ( part.getKind() ) {
          case PROGRAMS:
            if ( view.isPercussion() ) {
                pick(0, InstrumentView.WHOLE_INSTRUMENT);
            }
            break;
          case PERCUSSIONS:
            if ( !view.isPercussion() ) {
                pick(view.getProgramCount(), InstrumentView.WHOLE_INSTRUMENT);
            }
            break;
          case PREVIOUS:
            pickNeighbor(-1);
            break;
          case NEXT:
            pickNeighbor(1);
            break;
          case INSTRUMENT:
            pick(part.getIndex(), InstrumentView.WHOLE_INSTRUMENT);
            break;
          case TAB:
            view.setTab(part.getIndex());
            break;
          case DIAGRAM:
            pick(view.getInstrumentIndex(), part.getIndex());
            break;
          case OCTAVE_DOWN:
            view.moveTypingOctave(-1);
            break;
          case OCTAVE_UP:
            view.moveTypingOctave(1);
            break;
          default:
            break;
        }
    }

    public boolean processMouseMovedEvent(MouseEvent e)
    {
        final InstrumentViewPart part = view.findPart(e.getX(), e.getY());
        if ( part.isSameAs(view.getHovered()) ) {
            return false;
        }
        view.setHovered(part);
        return true;
    }

    /**
    The clicks of the event are positive towards the user
    */
    public boolean processMouseWheelEvent(MouseEvent e)
    {
        if ( e.getClicks() == 0 || e.getY() >= view.getMiddle() ||
             e.getX() >= view.getListScrollBox().getRight() ) {
            return false;
        }
        view.setFirstRow(view.getFirstRow() + WHEEL_ROWS * e.getClicks());
        return true;
    }

    /**
    A key that is held may come many times: only the first one plays
    */
    public boolean processKeyPressedEvent(KeyEvent e)
    {
        switch ( e.getKeycode() ) {
          case KeyEvent.KEY_LEFT:
            view.moveTypingOctave(-1);
            return true;
          case KeyEvent.KEY_RIGHT:
            view.moveTypingOctave(1);
            return true;
          case KeyEvent.KEY_UP:
            pickNeighbor(-1);
            return true;
          case KeyEvent.KEY_DOWN:
            pickNeighbor(1);
            return true;
          default:
            break;
        }
        final int semitone = PianoTypingKeys.findSemitone(e);
        if ( semitone < 0 ) {
            return false;
        }
        if ( typedKeys[semitone] < 0 ) {
            final int key = view.getTypingOctave() + semitone;
            if ( key < GeneralMidi.KEYS ) {
                typedKeys[semitone] = key;
                pressKey(key);
            }
        }
        return true;
    }

    public boolean processKeyReleasedEvent(KeyEvent e)
    {
        final int semitone = PianoTypingKeys.findSemitone(e);
        if ( semitone < 0 || typedKeys[semitone] < 0 ) {
            return false;
        }
        releaseKey(typedKeys[semitone]);
        typedKeys[semitone] = -1;
        return true;
    }
}
