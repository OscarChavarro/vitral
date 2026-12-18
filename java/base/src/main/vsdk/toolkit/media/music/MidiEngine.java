package vsdk.toolkit.media.music;

/**
What makes the sound of one `MidiSequence` for a `MidiPlayer`, in a thread of
its own: the player has the state that the user changes, and the engine only
plays from a position, or is silent.

Its methods are called from the thread of the player and do not wait for the
one of the sound.
*/
public interface MidiEngine
{
    /**
    Plays from a second of the sequence, with the programs, the controllers and
    the bends that the events before it left. When it plays already, it goes
    there. False when nothing can play it.
    */
    boolean play(double second);

    /**
    Silence
    */
    void stop();

    /**
    Whether it plays; what plays it may end by itself
    */
    boolean isPlaying();

    /**
    The second that is heard now, which goes on after the last event
    */
    double getPosition();

    /**
    The volume of a channel, from 0 to 127, or `MidiPlayer.OF_THE_SEQUENCE`
    */
    void setVolume(int channel, int volume);

    /**
    The pan of a channel, from 0 (left) to 127 (right), or
    `MidiPlayer.OF_THE_SEQUENCE`
    */
    void setPan(int channel, int pan);

    void setAudible(int channel, boolean audible);
}
