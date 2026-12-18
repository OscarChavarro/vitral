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
and equals keys zoom.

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
    private final MidiPlayer player;
    private ArrayList<MidiOutput> outputs;
    private int selectedOutput;
    private PianoRollListener listener;
    private PianoRollPart pressed;
    private double pressX;
    private double pressY;
    private double lastX;
    private double lastY;
    /// From the first side of the thumb pressed to the pointer
    private double grip;
    private boolean moved;
    private boolean resumeAfterSeek;

    /**
    @param inPlayer plays the music of the roll, or null for a music that is
    only seen
    */
    public PianoRollController(PianoRoll inRoll, MidiPlayer inPlayer)
    {
        roll = inRoll;
        player = inPlayer;
        outputs = new ArrayList<MidiOutput>();
        selectedOutput = -1;
        listener = null;
        pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        pressX = 0.0;
        pressY = 0.0;
        lastX = 0.0;
        lastY = 0.0;
        grip = 0.0;
        moved = false;
        resumeAfterSeek = false;
    }

    public PianoRoll getRoll()
    {
        return roll;
    }

    public void setListener(PianoRollListener inListener)
    {
        listener = inListener;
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

    public int getSelectedOutput()
    {
        return selectedOutput;
    }

    public void selectOutput(int index)
    {
        if ( player == null ) {
            return;
        }
        selectedOutput = index;
        player.setOutput(outputs.get(index));
        roll.setOutputName(outputs.get(index).getName());
        update();
    }

    /**
    The outputs that the listener was asked for are not available
    */
    public void refuseOutputs(String reason)
    {
        roll.setOutputNotice(reason);
    }

    private void selectNextOutput()
    {
        if ( outputs.size() > 1 ) {
            selectOutput((selectedOutput + 1) % outputs.size());
        }
        else if ( listener != null ) {
            listener.outputsRequested();
        }
    }

    /**
    Takes the position and the state of the player to the roll
    */
    public void update()
    {
        if ( player == null ) {
            return;
        }
        player.update();
        roll.setPlayback(player.getPosition(), player.getState() == MidiPlayerState.PLAYING,
            player.getState() == MidiPlayerState.PAUSED);
    }

    /**
    Whether the roll changes by itself
    */
    public boolean isAnimated()
    {
        return player != null && (player.getState() == MidiPlayerState.PLAYING || roll.isPlaying());
    }

    public void dispose()
    {
        if ( player != null ) {
            player.dispose();
        }
    }

    /**
    Plays, or pauses what plays
    */
    public void playOrPause()
    {
        if ( player == null ) {
            return;
        }
        if ( player.getState() == MidiPlayerState.PLAYING ) {
            player.pause();
        }
        else {
            player.play();
        }
        update();
    }

    private void stop()
    {
        if ( player != null ) {
            player.stop();
            roll.setFirstSecond(0.0);
            update();
        }
    }

    private void seek(double second)
    {
        if ( player != null ) {
            player.seek(second);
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
            resumeAfterSeek = player != null && player.getState() == MidiPlayerState.PLAYING;
            if ( resumeAfterSeek ) {
                player.pause();
            }
            seek(roll.getSecondAt(e.getX()));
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
        final boolean vertical = pressed.getKind() == PianoRollPartKind.KEY_SCROLL;
        final double place = vertical ? y : x;
        final double first = vertical ? thumb.getY() : thumb.getX();
        final double size = vertical ? thumb.getHeight() : thumb.getWidth();
        grip = place >= first && place < first + size ? place - first : 0.5 * size;
        stopFollowing();
        roll.moveThumb(pressed.getKind(), place - grip);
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
        if ( player != null ) {
            player.setVolume(track, value);
        }
    }

    private void setPan(int track, int value)
    {
        roll.getTrack(track).setPan(value);
        if ( player != null ) {
            player.setPan(track, value);
        }
    }

    private void stopFollowing()
    {
        if ( pressed.getKind() != PianoRollPartKind.MIXER_SCROLL && pressed.getKind() != PianoRollPartKind.KEY_SCROLL &&
             roll.isPlaying() ) {
            roll.setFollowing(false);
        }
    }

    public boolean processMouseDraggedEvent(MouseEvent e)
    {
        final double dx = e.getX() - lastX;
        final double dy = e.getY() - lastY;
        switch ( pressed.getKind() ) {
          case NONE:
            return false;
          case VOLUME:
          case PAN:
            moveSlider(e.getX());
            break;
          case RULER:
            seek(roll.getSecondAt(e.getX()));
            break;
          case MIXER_SCROLL:
          case TIME_SCROLL:
            roll.moveThumb(pressed.getKind(), e.getX() - grip);
            break;
          case KEY_SCROLL:
            roll.moveThumb(pressed.getKind(), e.getY() - grip);
            break;
          case MIXER:
            roll.moveMixer(-dx);
            break;
          case KEYS:
            roll.moveNotes(0.0, dy);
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
            return;
        }
        if ( Math.abs(x - pressX) > CLICK_DISTANCE || Math.abs(y - pressY) > CLICK_DISTANCE ) {
            moved = true;
            stopFollowing();
            roll.moveNotes(x - pressX, y - pressY);
        }
    }

    public boolean processMouseReleasedEvent(MouseEvent e)
    {
        final PianoRollPart part = pressed;
        pressed = new PianoRollPart(PianoRollPartKind.NONE, -1, -1);
        if ( part.getKind() == PianoRollPartKind.NONE ) {
            return false;
        }
        if ( part.getKind() == PianoRollPartKind.RULER && resumeAfterSeek ) {
            resumeAfterSeek = false;
            player.play();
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
            roll.setFollowing(!roll.isFollowing());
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
        for ( int i = 0; player != null && i < roll.getTrackCount(); i++ ) {
            player.setAudible(i, roll.isAudible(i));
        }
    }

    private void pick(int event)
    {
        roll.selectEvent(event);
        if ( listener != null ) {
            listener.eventPicked(event);
        }
    }

    /**
    The buttons zoom around what is heard when it is seen, or around the middle
    of the notes
    */
    private void zoomTime(double factor)
    {
        final PianoRollBox notes = roll.getNotesBox();
        final double x = roll.getXOf(roll.getPosition());
        final boolean seen = x >= notes.getX() && x <= notes.getRight();
        roll.zoomTime(factor, seen ? roll.getPosition() : roll.getSecondAt(notes.getX() + 0.5 * notes.getWidth()));
    }

    private void zoomKeys(double factor)
    {
        final PianoRollBox notes = roll.getNotesBox();
        roll.zoomKeys(factor, notes.getY() + 0.5 * notes.getHeight());
    }

    public boolean processMouseMovedEvent(MouseEvent e)
    {
        final PianoRollPart part = roll.findPart(e.getX(), e.getY());
        if ( part.isSameAs(roll.getHovered()) ) {
            return false;
        }
        roll.setHovered(part);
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
                roll.zoomKeys(factor, e.getY());
            }
            else {
                roll.zoomTime(factor, roll.getSecondAt(e.getX()));
            }
            return true;
          case KEYS:
            roll.zoomKeys(factor, e.getY());
            return true;
          case KEY_SCROLL:
            roll.moveNotes(0.0, -WHEEL_SCROLL * e.getClicks());
            return true;
          case RULER:
          case MARKERS:
          case MARKER:
          case TIME_SCROLL:
            scrollSideways(WHEEL_SCROLL * e.getClicks());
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
        else {
            scrollSideways(pixels);
        }
        return true;
    }

    private void scrollSideways(double pixels)
    {
        if ( roll.isPlaying() ) {
            roll.setFollowing(false);
        }
        roll.moveNotes(-pixels, 0.0);
    }

    public boolean processKeyPressedEvent(KeyEvent e)
    {
        switch ( e.keycode ) {
          case KeyEvent.KEY_SPACE:
            playOrPause();
            return true;
          case KeyEvent.KEY_HOME:
            stop();
            return true;
          case KeyEvent.KEY_LEFT:
            seek(roll.getPosition() - 1.0);
            roll.reveal(roll.getPosition());
            return true;
          case KeyEvent.KEY_RIGHT:
            seek(roll.getPosition() + 1.0);
            roll.reveal(roll.getPosition());
            return true;
          case KeyEvent.KEY_UP:
            roll.moveNotes(0.0, KEY_STEP);
            return true;
          case KeyEvent.KEY_DOWN:
            roll.moveNotes(0.0, -KEY_STEP);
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
