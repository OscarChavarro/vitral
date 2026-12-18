package vsdk.toolkit.gui.music.pianoroll;

/**
A note of a `PianoRollTrack`: a key of the piano pressed from a second to
another one
*/
public final class PianoRollNote
{
    private final int key;
    private final int velocity;
    private final double start;
    private final double end;
    private final int event;

    /**
    @param inVelocity how hard the key is pressed, from 0 to 127
    @param inEvent the index, in the music, of the event that presses the key
    */
    public PianoRollNote(int inKey, int inVelocity, double inStart, double inEnd, int inEvent)
    {
        key = inKey;
        velocity = inVelocity;
        start = inStart;
        end = inEnd;
        event = inEvent;
    }

    public int getKey()
    {
        return key;
    }

    public int getVelocity()
    {
        return velocity;
    }

    public double getStart()
    {
        return start;
    }

    public double getEnd()
    {
        return end;
    }

    public int getEvent()
    {
        return event;
    }
}
