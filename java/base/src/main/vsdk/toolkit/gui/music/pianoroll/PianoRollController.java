package vsdk.toolkit.gui.music.pianoroll;

import java.util.ArrayList;

import vsdk.toolkit.gui.Controller;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.media.music.MidiOutput;
import vsdk.toolkit.media.music.MidiPlayer;
import vsdk.toolkit.media.music.MidiPlayerState;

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
and equals keys zoom. In the vertical layout the up and down arrows are the ones
of the time, and the left and right ones those of the keys; the notes that fall
are the ones of the music that is heard, so dragging them, the wheel and the
scroll bar of the time move the music.

Before each frame, `update` takes the position of the player to the roll, and
while `isAnimated` is true there is another frame to draw.
*/
public class PianoRollController extends Controller
{
    /// How far the pointer goes between its press and its release in a click, in pixels
    public static final double CLICK_DISTANCE = 4.0;
    private static final double ZOOM_STEP = 1.25;
    private static final double WHEEL_SCROLL = 60.0;
    private static final double KEY_STEP = 40.0;

    private final PianoRoll roll;
    /// BORROW: player of the caller, may be null; must outlive this controller.
    private final MidiPlayer playerRef;
    /// BORROW: outputs of the caller, who releases them; they must outlive this controller.
    private ArrayList<MidiOutput> outputs;
    private int selectedOutput;
    /// Whether the listener may know other outputs
    private boolean moreOutputs;
    /// BORROW: listener of the caller, may be null; must outlive this controller or be replaced
    /// before.
    private PianoRollListener listenerRef;
    private PianoRollPart pressed;
    private double pressX;
    private double pressY;
    private double lastX;
    private double lastY;
    /// From the first side of the thumb pressed to the pointer
    private double grip;
    private boolean moved;
    private boolean resumeAfterSeek;
    /// Whether the pointer is over the surface
    private boolean pointed;

    /**
    @param inPlayerRef plays the music of the roll, or null for a music that is
    only seen
    */
    /// BORROW: `inPlayerRef`: kept in attribute `playerRef` (see its owner).
    public PianoRollController(PianoRoll inRoll, MidiPlayer inPlayerRef)
    {
        roll = inRoll;
        playerRef = inPlayerRef;
        outputs = new ArrayList<MidiOutput>();
        selectedOutput = -1;
        moreOutputs = true;
        listenerRef = null;
        pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        pressX = 0.0;
        pressY = 0.0;
        lastX = 0.0;
        lastY = 0.0;
        grip = 0.0;
        moved = false;
        resumeAfterSeek = false;
        pointed = false;
    }

    public PianoRoll getRoll()
    {
        return roll;
    }

    /// BORROW: `inListenerRef`: kept in attribute `listenerRef` (see its owner).
    public void setListener(PianoRollListener inListenerRef)
    {
        listenerRef = inListenerRef;
    }

    /**
    Where the player may be heard. The output selected goes on when there is
    another one with its name, and if not, the first one is selected.
    */
    public void setOutputs(ArrayList<MidiOutput> inOutputs)
    {
        outputs = new ArrayList<MidiOutput>(inOutputs);
        final int found = findOutput(roll.getOutputName());
        if ( found >= 0 ) {
            selectedOutput = found;
        }
        else if ( !outputs.isEmpty() ) {
            selectOutput(0);
        }
    }

    /**
    The index of the first output with a name, or -1
    */
    public int findOutput(String name)
    {
        for ( int i = 0; i < outputs.size(); i++ ) {
            if ( outputs.get(i).getName().equals(name) ) {
                return i;
            }
        }
        return -1;
    }

    public int getOutputCount()
    {
        return outputs.size();
    }

    public String getOutputName(int index)
    {
        return outputs.get(index).getName();
    }

    public int getSelectedOutput()
    {
        return selectedOutput;
    }

    public void selectOutput(int index)
    {
        if ( playerRef == null ) {
            return;
        }
        selectedOutput = index;
        playerRef.setOutput(outputs.get(index));
        roll.setOutputName(outputs.get(index).getName());
        update();
    }

    /**
    Selects the note or the marker of an event of the music, and goes to it when
    it is out of the view; what plays goes on
    @param event -1 for none
    */
    public void selectEvent(int event)
    {
        roll.selectEvent(event);
        if ( !roll.isPlaying() ) {
            moveMusicToTheRoll();
        }
    }

    /**
    The outputs that the listener was asked for are not available
    */
    public void refuseOutputs(String reason)
    {
        moreOutputs = false;
        roll.setOutputNotice(reason);
    }

    /**
    Whether the listener may know other outputs than the ones that it gave: it is asked for them after the last one.
    They are there until it is said otherwise or they are refused.
    */
    public void setMoreOutputs(boolean inMoreOutputs)
    {
        moreOutputs = inMoreOutputs;
    }

    public boolean hasMoreOutputs()
    {
        return moreOutputs;
    }

    /**
    Asks the listener for other outputs
    */
    public void requestOutputs()
    {
        if ( listenerRef != null ) {
            listenerRef.outputsRequested();
        }
    }

    /**
    What the button of the output does, where the surface has no list of them: after the last one, the listener is asked
    for other ones, or else the first one comes again
    */
    private void selectNextOutput()
    {
        if ( selectedOutput + 1 < outputs.size() ) {
            selectOutput(selectedOutput + 1);
        }
        else if ( listenerRef != null && (moreOutputs || outputs.size() < 2) ) {
            requestOutputs();
        }
        else if ( outputs.size() > 1 ) {
            selectOutput(0);
        }
    }

    /**
    Takes the position and the state of the player to the roll
    */
    public void update()
    {
        if ( playerRef == null ) {
            return;
        }
        playerRef.update();
        roll.setPlayback(playerRef.getPosition(), playerRef.getState() == MidiPlayerState.PLAYING,
            playerRef.getState() == MidiPlayerState.PAUSED);
        if ( pointed && roll.isPlaying() && pressed.getKind() == PianoRollPartKind.NONE ) {
            // The notes move under a pointer that does not
            roll.setHovered(roll.findPart(roll.getPointerX(), roll.getPointerY()));
        }
    }

    /**
    Whether the roll changes by itself
    */
    public boolean isAnimated()
    {
        return playerRef != null && (playerRef.getState() == MidiPlayerState.PLAYING || roll.isPlaying());
    }

    public void dispose()
    {
        if ( playerRef != null ) {
            playerRef.dispose();
        }
    }

    /**
    Plays, or pauses what plays
    */
    public void playOrPause()
    {
        if ( playerRef == null ) {
            return;
        }
        if ( playerRef.getState() == MidiPlayerState.PLAYING ) {
            playerRef.pause();
        }
        else {
            playerRef.play();
        }
        update();
    }

    private void stop()
    {
        if ( playerRef != null ) {
            playerRef.stop();
            roll.setFirstSecond(0.0);
            update();
        }
    }

    private void seek(double second)
    {
        if ( playerRef != null ) {
            playerRef.seek(second);
            update();
        }
        else if ( roll.isVertical() ) {
            roll.setPlayback(second, false, false);
        }
    }

    /**
    In the vertical layout, the music goes to the second that the roll was moved
    to
    */
    private void moveMusicToTheRoll()
    {
        if ( roll.isVertical() && roll.getFirstSecond() != roll.getPosition() ) {
            seek(roll.getFirstSecond());
        }
    }

    /**
    What plays waits until the pointer leaves what moves it
    */
    private void holdMusic()
    {
        if ( playerRef != null && playerRef.getState() == MidiPlayerState.PLAYING ) {
            resumeAfterSeek = true;
            playerRef.pause();
            update();
        }
    }

    public boolean processMousePressedEvent(MouseEvent e)
    {
        if ( e.getButton() != MouseEvent.BUTTON1 ) {
            return false;
        }
        pressed = roll.findPart(e.getX(), e.getY());
        pressX = e.getX();
        pressY = e.getY();
        lastX = pressX;
        lastY = pressY;
        moved = false;
        switch ( pressed.getKind() ) {
          case VOLUME:
          case PAN:
            moveSlider(e.getX());
            break;
          case RULER:
            if ( !roll.isVertical() ) {
                holdMusic();
                seek(roll.getSecondAt(e.getX(), e.getY()));
            }
            break;
          case MIXER_SCROLL:
          case TIME_SCROLL:
          case KEY_SCROLL:
            takeThumb(e.getX(), e.getY());
            break;
          default:
            break;
        }
        return true;
    }

    /**
    The thumb is taken where it is pressed; a press out of it brings its middle
    to the pointer
    */
    private void takeThumb(double x, double y)
    {
        final PianoRollBox thumb = roll.getThumbBox(pressed.getKind());
        final boolean upright = roll.isUpright(pressed.getKind());
        final double place = upright ? y : x;
        final double first = upright ? thumb.getY() : thumb.getX();
        final double size = upright ? thumb.getHeight() : thumb.getWidth();
        grip = place >= first && place < first + size ? place - first : 0.5 * size;
        takeTime();
        moveThumb(x, y);
    }

    private void moveThumb(double x, double y)
    {
        roll.moveThumb(pressed.getKind(), (roll.isUpright(pressed.getKind()) ? y : x) - grip);
        moveMusicToTheRoll();
    }

    private void moveSlider(double x)
    {
        final int value = roll.getSliderValueAt(pressed.getKind(), pressed.getTrack(), x);
        if ( pressed.getKind() == PianoRollPartKind.VOLUME ) {
            setVolume(pressed.getTrack(), value);
        }
        else {
            setPan(pressed.getTrack(), value);
        }
    }

    private void setVolume(int track, int value)
    {
        roll.getTrack(track).setVolume(value);
        if ( playerRef != null ) {
            playerRef.setVolume(track, value);
        }
    }

    private void setPan(int track, int value)
    {
        roll.getTrack(track).setPan(value);
        if ( playerRef != null ) {
            playerRef.setPan(track, value);
        }
    }

    /**
    The user moves the time: the roll does not follow the music anymore, or the
    music follows the roll in the vertical layout
    */
    private void takeTime()
    {
        if ( pressed.getKind() == PianoRollPartKind.MIXER_SCROLL ||
             pressed.getKind() == PianoRollPartKind.KEY_SCROLL ) {
            return;
        }
        if ( roll.isVertical() ) {
            holdMusic();
        }
        else if ( roll.isPlaying() ) {
            roll.setFollowing(false);
        }
    }

    public boolean processMouseDraggedEvent(MouseEvent e)
    {
        final double dx = e.getX() - lastX;
        final double dy = e.getY() - lastY;
        roll.setPointer(e.getX(), e.getY());
        switch ( pressed.getKind() ) {
          case NONE:
            return false;
          case VOLUME:
          case PAN:
            moveSlider(e.getX());
            break;
          case RULER:
            if ( roll.isVertical() ) {
                dragNotes(e.getX(), e.getY(), dx, dy);
            }
            else {
                seek(roll.getSecondAt(e.getX(), e.getY()));
            }
            break;
          case MIXER_SCROLL:
          case TIME_SCROLL:
          case KEY_SCROLL:
            moveThumb(e.getX(), e.getY());
            break;
          case MIXER:
            roll.moveMixer(-dx);
            break;
          case KEYS:
            moveKeys(roll.isVertical() ? dx : dy);
            break;
          case NOTES:
          case NOTE:
          case MARKERS:
          case MARKER:
            dragNotes(e.getX(), e.getY(), dx, dy);
            break;
          default:
            return false;
        }
        lastX = e.getX();
        lastY = e.getY();
        return true;
    }

    /**
    The notes move once the pointer is far from where it was pressed: before, it
    may be a click
    */
    private void dragNotes(double x, double y, double dx, double dy)
    {
        if ( moved ) {
            roll.moveNotes(dx, dy);
            moveMusicToTheRoll();
            return;
        }
        if ( Math.abs(x - pressX) > CLICK_DISTANCE || Math.abs(y - pressY) > CLICK_DISTANCE ) {
            moved = true;
            takeTime();
            roll.moveNotes(x - pressX, y - pressY);
            moveMusicToTheRoll();
        }
    }

    /**
    Moves the notes along the keys: down, or to the right when they fall
    */
    private void moveKeys(double pixels)
    {
        roll.moveNotes(roll.isVertical() ? pixels : 0.0, roll.isVertical() ? 0.0 : pixels);
    }

    public boolean processMouseReleasedEvent(MouseEvent e)
    {
        final PianoRollPart part = pressed;
        pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        if ( part.getKind() == PianoRollPartKind.NONE ) {
            return false;
        }
        if ( resumeAfterSeek ) {
            resumeAfterSeek = false;
            playerRef.play();
            update();
        }
        if ( !moved && roll.findPart(e.getX(), e.getY()).isSameAs(part) ) {
            click(part);
        }
        return true;
    }

    private void click(PianoRollPart part)
    {
        switch ( part.getKind() ) {
          case SHOW_ALL:
            roll.showAll(true);
            break;
          case SHOW_NONE:
            roll.showAll(false);
            break;
          case VERTICAL_LAYOUT:
            roll.setVertical(!roll.isVertical());
            break;
          case PLAY:
            playOrPause();
            break;
          case STOP:
            stop();
            break;
          case TIME_ZOOM_OUT:
            zoomTime(1.0 / ZOOM_STEP);
            break;
          case TIME_ZOOM_IN:
            zoomTime(ZOOM_STEP);
            break;
          case KEY_ZOOM_OUT:
            zoomKeys(1.0 / ZOOM_STEP);
            break;
          case KEY_ZOOM_IN:
            zoomKeys(ZOOM_STEP);
            break;
          case FIT:
            roll.fit();
            break;
          case FOLLOW:
            if ( !roll.isVertical() ) {
                roll.setFollowing(!roll.isFollowing());
            }
            break;
          case RULER:
            if ( roll.isVertical() ) {
                seek(roll.getSecondAt(pressX, pressY));
            }
            break;
          case OUTPUT:
            selectNextOutput();
            break;
          case NOTE:
            pick(roll.getTrack(part.getTrack()).getNote(part.getElement()).getEvent());
            break;
          case MARKER:
            pick(roll.getTrack(part.getTrack()).getMarker(part.getElement()).getEvent());
            break;
          default:
            clickTrack(part);
            break;
        }
    }

    private void clickTrack(PianoRollPart part)
    {
        if ( part.getTrack() < 0 ) {
            return;
        }
        final PianoRollTrack track = roll.getTrack(part.getTrack());
        switch ( part.getKind() ) {
          case TRACK:
            track.setVisible(!track.isVisible());
            break;
          case MUTE:
            track.setMuted(!track.isMuted());
            mix();
            break;
          case SOLO:
            track.setSoloed(!track.isSoloed());
            mix();
            break;
          case VOLUME_VALUE:
            setVolume(part.getTrack(), PianoRollTrack.OF_THE_MUSIC);
            break;
          case PAN_VALUE:
            setPan(part.getTrack(), PianoRollTrack.OF_THE_MUSIC);
            break;
          default:
            break;
        }
    }

    /**
    The player hears the tracks that the mute and the solo of all of them leave
    */
    private void mix()
    {
        for ( int i = 0; playerRef != null && i < roll.getTrackCount(); i++ ) {
            playerRef.setAudible(i, roll.isAudible(i));
        }
    }

    private void pick(int event)
    {
        roll.selectEvent(event);
        if ( listenerRef != null ) {
            listenerRef.eventPicked(event);
        }
    }

    /**
    The buttons zoom around what is heard when it is seen, or around the middle
    of the notes
    */
    private void zoomTime(double factor)
    {
        final double first = roll.getFirstSecond();
        final double span = roll.getTimeSpan();
        final boolean seen = roll.getPosition() >= first && roll.getPosition() <= first + span;
        roll.zoomTime(factor, seen ? roll.getPosition() : first + 0.5 * span);
    }

    private void zoomKeys(double factor)
    {
        final PianoRollBox notes = roll.getNotesBox();
        roll.zoomKeys(factor, notes.getX() + 0.5 * notes.getWidth(), notes.getY() + 0.5 * notes.getHeight());
    }

    public boolean processMouseMovedEvent(MouseEvent e)
    {
        final PianoRollPart part = roll.findPart(e.getX(), e.getY());
        pointed = true;
        roll.setPointer(e.getX(), e.getY());
        if ( part.isSameAs(roll.getHovered()) ) {
            // The text beside the pointer goes with it
            return roll.getPointerText().length() > 0;
        }
        roll.setHovered(part);
        return true;
    }

    /**
    The pointer leaves the surface
    */
    public boolean processMouseExitedEvent()
    {
        pointed = false;
        if ( roll.getHovered().getKind() == PianoRollPartKind.NONE ) {
            return false;
        }
        roll.setHovered(new PianoRollPart(PianoRollPartKind.NONE, -1, -1));
        return true;
    }

    /**
    The clicks of the event are positive towards the user
    */
    public boolean processMouseWheelEvent(MouseEvent e)
    {
        final PianoRollPart part = roll.findPart(e.getX(), e.getY());
        final double factor = e.getClicks() > 0 ? 1.0 / ZOOM_STEP : ZOOM_STEP;
        if ( e.getClicks() == 0 ) {
            return false;
        }
        switch ( part.getKind() ) {
          case NOTES:
          case NOTE:
            if ( (e.getModifiers() & MouseEvent.CTRL_DOWN_MASK) != 0 ) {
                roll.zoomKeys(factor, e.getX(), e.getY());
            }
            else {
                roll.zoomTime(factor, roll.getSecondAt(e.getX(), e.getY()));
            }
            return true;
          case KEYS:
            roll.zoomKeys(factor, e.getX(), e.getY());
            return true;
          case KEY_SCROLL:
            moveKeys(-WHEEL_SCROLL * e.getClicks());
            return true;
          case RULER:
          case MARKERS:
          case MARKER:
          case TIME_SCROLL:
            scrollTime((roll.isVertical() ? -WHEEL_SCROLL : WHEEL_SCROLL) * e.getClicks());
            return true;
          default:
            if ( !roll.getMixerPanelBox().contains(e.getX(), e.getY()) ) {
                return false;
            }
            roll.moveMixer(WHEEL_SCROLL * e.getClicks());
            return true;
        }
    }

    /**
    The sideways wheel, or two fingers on a touchpad: the mixer or the notes, as
    the pointer is over one or the others
    @param pixels positive to the right
    */
    public boolean processSidewaysWheel(double y, double pixels)
    {
        if ( roll.getMixerPanelBox().contains(0.0, y) ) {
            roll.moveMixer(pixels);
        }
        else if ( roll.isVertical() ) {
            moveKeys(-pixels);
        }
        else {
            scrollTime(pixels);
        }
        return true;
    }

    /**
    @param pixels positive to what is heard later
    */
    private void scrollTime(double pixels)
    {
        if ( roll.isVertical() ) {
            roll.moveNotes(0.0, pixels);
            moveMusicToTheRoll();
            return;
        }
        if ( roll.isPlaying() ) {
            roll.setFollowing(false);
        }
        roll.moveNotes(-pixels, 0.0);
    }

    private void moveInTime(double seconds)
    {
        seek(roll.getPosition() + seconds);
        roll.reveal(roll.getPosition());
    }

    public boolean processKeyPressedEvent(KeyEvent e)
    {
        switch ( e.getKeycode() ) {
          case KeyEvent.KEY_SPACE:
            playOrPause();
            return true;
          case KeyEvent.KEY_HOME:
            stop();
            return true;
          case KeyEvent.KEY_LEFT:
            if ( roll.isVertical() ) {
                moveKeys(KEY_STEP);
            }
            else {
                moveInTime(-1.0);
            }
            return true;
          case KeyEvent.KEY_RIGHT:
            if ( roll.isVertical() ) {
                moveKeys(-KEY_STEP);
            }
            else {
                moveInTime(1.0);
            }
            return true;
          case KeyEvent.KEY_UP:
            if ( roll.isVertical() ) {
                moveInTime(1.0);
            }
            else {
                moveKeys(KEY_STEP);
            }
            return true;
          case KeyEvent.KEY_DOWN:
            if ( roll.isVertical() ) {
                moveInTime(-1.0);
            }
            else {
                moveKeys(-KEY_STEP);
            }
            return true;
          case KeyEvent.KEY_MINUS:
            zoomTime(1.0 / ZOOM_STEP);
            return true;
          case KeyEvent.KEY_EQUALS:
            zoomTime(ZOOM_STEP);
            return true;
          default:
            return false;
        }
    }
}
