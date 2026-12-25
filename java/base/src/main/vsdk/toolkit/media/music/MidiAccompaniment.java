package vsdk.toolkit.media.music;

/**
A music that goes with something that has its own time, such as the recording of
a game: it starts where the other one is, is paused with it, and starts again
each time it ends.
*/
public class MidiAccompaniment
{
    /// OWN: part of this object; released with it.
    private final MidiPlayer player;
    /// Whether it goes with the other one, though nothing could play it
    private boolean going;

    /**
    The player is of this accompaniment, which disposes it
    */
    /// OWN: `inPlayer`: ownership passes to this object; released with it.
    public MidiAccompaniment(MidiPlayer inPlayer)
    {
        player = inPlayer;
        going = false;
    }

    /**
    Goes with what it accompanies: to be called in each frame of what shows it.
    While both play, the music keeps its own pace.
    @param seconds the time of the other one when it starts or goes on
    */
    public void follow(double seconds)
    {
        if ( player.getDuration() <= 0.0 ) {
            return;
        }
        if ( !going ) {
            going = true;
            player.seek(seconds % player.getDuration());
            player.play();
        }
        else if ( player.getState() == MidiPlayerState.PLAYING && player.getPosition() >= player.getDuration() ) {
            player.seek(0.0);
        }
    }

    /**
    Silence until it follows again
    */
    public void pause()
    {
        going = false;
        player.pause();
    }

    public void dispose()
    {
        going = false;
        player.dispose();
    }
}
