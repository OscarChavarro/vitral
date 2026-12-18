package vsdk.toolkit.gui.music.pianoroll;

/**
An event of a `PianoRollTrack` that is not a note: a change of program, of a
controller, of the pitch bend... at a second, with what it says
*/
public final class PianoRollMarker
{
    private final double time;
    private final String text;
    private final int event;

    /**
    @param inEvent the index of the event in the music
    */
    public PianoRollMarker(double inTime, String inText, int inEvent)
    {
        time = inTime;
        text = inText;
        event = inEvent;
    }

    public double getTime()
    {
        return time;
    }

    public String getText()
    {
        return text;
    }

    public int getEvent()
    {
        return event;
    }
}
