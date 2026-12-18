package vsdk.toolkit.media.sound;

/**
A player of a `PcmSound`: it plays, pauses, stops and goes to a position, and
tells its state and its position. It does not depend on any platform: the
sound is heard through a `PcmSoundOutput`, which only plays from a position
to the end. A `MediaPlayerBar` shows it, and a `MediaPlayerBarController`
controls it with the pointer.

The end of the sound is found when the state or the position are asked, so
that no thread of the output calls the player: every method is called from
one thread.
*/
public class PcmSoundPlayer
{
    public static final int STOPPED = 0;
    public static final int PLAYING = 1;
    public static final int PAUSED = 2;

    private final PcmSound sound;
    private final PcmSoundOutput output;
    private int state;
    /// Where it is when it does not play
    private double restPosition;

    /**
    The output is of this player: `dispose` disposes it
    */
    public PcmSoundPlayer(PcmSound inSound, PcmSoundOutput inOutput)
    {
        sound = inSound;
        output = inOutput;
        state = STOPPED;
        restPosition = 0.0;
    }

    public PcmSound getSound()
    {
        return sound;
    }

    /**
    The length of the sound, in seconds
    */
    public double getDuration()
    {
        return sound.getDuration();
    }

    /**
    STOPPED, PLAYING or PAUSED; a sound that plays to its end is STOPPED
    */
    public int getState()
    {
        if ( state == PLAYING && !output.isPlaying() ) {
            stop();
        }
        return state;
    }

    /**
    Where the sound is, in seconds from its start: 0 when it is stopped, where
    it was paused when it is paused
    */
    public double getPosition()
    {
        return getState() == PLAYING ? inside(output.getPosition()) : restPosition;
    }

    private double inside(double seconds)
    {
        return Math.max(0.0, Math.min(getDuration(), seconds));
    }

    /**
    Plays from the position, or from the start when it is stopped or at the
    end. False when the sound is empty or the platform can not play it; the
    state is then kept.
    */
    public boolean play()
    {
        if ( getState() == PLAYING ) {
            return true;
        }
        if ( getDuration() <= 0.0 ) {
            return false;
        }
        final double from = restPosition < getDuration() ? restPosition : 0.0;
        if ( !output.start(from) ) {
            return false;
        }
        restPosition = from;
        state = PLAYING;
        return true;
    }

    /**
    Stops playing and keeps the position
    */
    public void pause()
    {
        if ( getState() != PLAYING ) {
            return;
        }
        restPosition = getPosition();
        output.stop();
        state = PAUSED;
    }

    /**
    Stops playing and goes back to the start
    */
    public void stop()
    {
        output.stop();
        restPosition = 0.0;
        state = STOPPED;
    }

    /**
    Goes to a position, in seconds from the start, kept inside the sound; it
    keeps playing when it plays, and a stopped sound is then paused there
    */
    public void seek(double seconds)
    {
        final int before = getState();
        restPosition = inside(seconds);
        if ( before == PLAYING ) {
            output.stop();
            state = output.start(restPosition) ? PLAYING : PAUSED;
        }
        else if ( before == STOPPED && restPosition > 0.0 ) {
            state = PAUSED;
        }
    }

    /**
    Stops playing and frees the resources of the output
    */
    public void dispose()
    {
        stop();
        output.dispose();
    }
}
