package vsdk.toolkit.media.music;

/**
Plays a `MidiSequence` in a `MidiOutput`: it pauses, stops and goes to any
position. The sound is made by the `MidiEngine` of the output, in a thread of
its own.

Each channel has a mixer over the sequence: a volume and a pan, the ones that
the sequence gives (`OF_THE_SEQUENCE`) until others are set, and whether it is
heard.

Its methods are of one thread.
*/
public class MidiPlayer
{
    /// The seconds after the last event, while the last notes fade
    public static final double TAIL = 1.0;
    /// The volume and the pan of a channel that follows the events
    public static final int OF_THE_SEQUENCE = -1;

    private final MidiSequence sequence;
    private final double duration;
    private final int[] volumes;
    private final int[] pans;
    private final boolean[] audible;
    /// OWN: part of this object; released with it, or in `MidiPlayer.setOutput`.
    private MidiEngine engine;
    private MidiPlayerState state;
    /// The second where it plays from when it does not play
    private double start;

    public MidiPlayer(MidiSequence inSequence, MidiOutput output)
    {
        sequence = inSequence;
        duration = new MidiTempoMap(inSequence).getSeconds(inSequence.getLastTick());
        volumes = new int[GeneralMidi.CHANNELS];
        pans = new int[GeneralMidi.CHANNELS];
        audible = new boolean[GeneralMidi.CHANNELS];
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            volumes[i] = OF_THE_SEQUENCE;
            pans[i] = OF_THE_SEQUENCE;
            audible[i] = true;
        }
        engine = output.createEngine(inSequence);
        state = MidiPlayerState.STOPPED;
        start = 0.0;
    }

    /**
    Changes where the music is heard, and goes on there from the same position
    */
    public void setOutput(MidiOutput output)
    {
        final boolean playing = state == MidiPlayerState.PLAYING;
        pause();
        engine = output.createEngine(sequence);
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            engine.setVolume(i, volumes[i]);
            engine.setPan(i, pans[i]);
            engine.setAudible(i, audible[i]);
        }
        if ( playing ) {
            play();
        }
    }

    /**
    The seconds of the sequence, from 0 to its last event
    */
    public double getDuration()
    {
        return duration;
    }

    public MidiPlayerState getState()
    {
        return state;
    }

    /**
    The second that is heard now
    */
    public double getPosition()
    {
        return state == MidiPlayerState.PLAYING ? Math.min(duration, engine.getPosition()) : start;
    }

    /**
    Plays from the position, or from the start when it is the end. False when
    nothing plays it.
    */
    public boolean play()
    {
        if ( state == MidiPlayerState.PLAYING ) {
            return true;
        }
        if ( start >= duration ) {
            start = 0.0;
        }
        if ( !engine.play(start) ) {
            return false;
        }
        state = MidiPlayerState.PLAYING;
        return true;
    }

    public void pause()
    {
        if ( state == MidiPlayerState.PLAYING ) {
            start = getPosition();
            engine.stop();
            state = MidiPlayerState.PAUSED;
        }
    }

    /**
    Stops at the start
    */
    public void stop()
    {
        engine.stop();
        start = 0.0;
        state = MidiPlayerState.STOPPED;
    }

    /**
    Goes to a second of the sequence, and goes on from there when it plays
    */
    public void seek(double seconds)
    {
        start = Math.max(0.0, Math.min(duration, seconds));
        if ( state == MidiPlayerState.PLAYING ) {
            engine.play(start);
        }
        else if ( start > 0.0 ) {
            state = MidiPlayerState.PAUSED;
        }
    }

    /**
    Stops when the sequence ended, or the engine did: to be called while it
    plays, once in a frame of what shows it
    */
    public void update()
    {
        if ( state == MidiPlayerState.PLAYING &&
             (!engine.isPlaying() || engine.getPosition() >= duration + TAIL) ) {
            stop();
        }
    }

    public void dispose()
    {
        stop();
    }

    /**
    The volume set to a channel, from 0 to 127, or OF_THE_SEQUENCE
    */
    public int getVolume(int channel)
    {
        return volumes[channel];
    }

    public void setVolume(int channel, int volume)
    {
        volumes[channel] = volume;
        engine.setVolume(channel, volume);
    }

    /**
    The pan set to a channel, from 0 (left) to 127 (right), or
    OF_THE_SEQUENCE
    */
    public int getPan(int channel)
    {
        return pans[channel];
    }

    public void setPan(int channel, int pan)
    {
        pans[channel] = pan;
        engine.setPan(channel, pan);
    }

    public void setAudible(int channel, boolean inAudible)
    {
        audible[channel] = inAudible;
        engine.setAudible(channel, inAudible);
    }

    public boolean isAudible(int channel)
    {
        return audible[channel];
    }
}
