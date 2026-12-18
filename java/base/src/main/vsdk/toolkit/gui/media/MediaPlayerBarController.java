package vsdk.toolkit.gui.media;

import vsdk.toolkit.gui.Controller;
import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.media.sound.PcmSoundPlayer;

/**
Joins a `MediaPlayerBar` with the `PcmSoundPlayer` that it shows: it takes the
mouse events of the toolkit, in pixels of the surface, and plays, pauses,
stops or moves the sound as the part of the bar that they touch. The program
that has the surface only converts its events, asks this controller first
(each method gives whether the event was for the bar), and draws the bar.

The sound pauses while its knob is dragged, and goes on from there when it is
released if it played.

Before each frame, `update` takes the position and the state of the player to
the bar, and while `isAnimated` is true there is another frame to draw.
*/
public class MediaPlayerBarController extends Controller
{
    private final MediaPlayerBar bar;
    private PcmSoundPlayer player;
    /// Whether the pointer was pressed on the bar and not released yet
    private boolean pressed;
    private boolean resumeAfterScrub;

    public MediaPlayerBarController(MediaPlayerBar inBar)
    {
        bar = inBar;
        player = null;
        pressed = false;
        resumeAfterScrub = false;
    }

    public MediaPlayerBar getBar()
    {
        return bar;
    }

    /**
    The player of the bar, or null when there is nothing to play, and so no bar
    to draw
    */
    public PcmSoundPlayer getPlayer()
    {
        return player;
    }

    /**
    Shows a player with a title, and disposes the one before; null leaves
    nothing to play
    */
    public void showPlayer(PcmSoundPlayer inPlayer, String title)
    {
        if ( player != null && player != inPlayer ) {
            player.dispose();
        }
        player = inPlayer;
        pressed = false;
        resumeAfterScrub = false;
        bar.setTitle(title);
        bar.setDuration(player == null ? 0.0 : player.getDuration());
        update();
    }

    /**
    Takes the position and the state of the player to the bar
    */
    public void update()
    {
        if ( player == null ) {
            bar.setPosition(0.0);
            bar.setState(PcmSoundPlayer.STOPPED);
            return;
        }
        if ( !bar.isScrubbing() ) {
            bar.setPosition(player.getPosition());
        }
        bar.setState(player.getState());
    }

    /**
    Whether the bar changes by itself: the sound plays, or it ended and the bar
    does not show it yet
    */
    public boolean isAnimated()
    {
        return player != null &&
            (player.getState() == PcmSoundPlayer.PLAYING || bar.getState() != player.getState());
    }

    /**
    A button sinks, or the knob is taken
    */
    public boolean processMousePressedEvent(MouseEvent e)
    {
        if ( player == null || e.getButton() != MouseEvent.BUTTON1 ||
             bar.press(e.getX(), e.getY()) == MediaPlayerBar.NONE ) {
            return false;
        }
        pressed = true;
        if ( bar.isScrubbing() ) {
            resumeAfterScrub = player.getState() == PcmSoundPlayer.PLAYING;
            player.pause();
            player.seek(bar.getPosition());
        }
        return true;
    }

    /**
    The knob follows the pointer, also out of the bar. Every event is for the
    bar while the pointer is pressed on it.
    */
    public boolean processMouseDraggedEvent(MouseEvent e)
    {
        if ( !pressed ) {
            return false;
        }
        if ( bar.drag(e.getX(), e.getY()) ) {
            player.seek(bar.getPosition());
        }
        return true;
    }

    /**
    The button clicked acts, or the sound goes on from the knob
    */
    public boolean processMouseReleasedEvent(MouseEvent e)
    {
        if ( !pressed ) {
            return false;
        }
        pressed = false;
        switch ( bar.release(e.getX(), e.getY()) ) {
            case MediaPlayerBar.PLAY_PAUSE:
                if ( player.getState() == PcmSoundPlayer.PLAYING ) {
                    player.pause();
                }
                else {
                    player.play();
                }
                break;
            case MediaPlayerBar.STOP:
                player.stop();
                break;
            case MediaPlayerBar.TRACK:
            case MediaPlayerBar.KNOB:
                player.seek(bar.getPosition());
                if ( resumeAfterScrub ) {
                    player.play();
                }
                break;
            default:
                break;
        }
        resumeAfterScrub = false;
        update();
        return true;
    }

    /**
    The part under the pointer, not pressed, is lighter
    */
    public boolean processMouseMovedEvent(MouseEvent e)
    {
        if ( player == null ) {
            return false;
        }
        bar.hover(e.getX(), e.getY());
        return bar.getHoveredPart() != MediaPlayerBar.NONE;
    }
}
