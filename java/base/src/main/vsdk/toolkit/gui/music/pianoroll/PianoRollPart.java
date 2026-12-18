package vsdk.toolkit.gui.music.pianoroll;

/**
A part of a `PianoRoll` that the pointer touches: one of its kinds, and for the
parts of a track, a note or a marker the index of the track and of the element
in it
*/
public final class PianoRollPart
{
    private final PianoRollPartKind kind;
    private final int track;
    private final int element;

    public PianoRollPart(PianoRollPartKind inKind, int inTrack, int inElement)
    {
        kind = inKind;
        track = inTrack;
        element = inElement;
    }

    public PianoRollPartKind getKind()
    {
        return kind;
    }

    /**
    The index of the track, or -1
    */
    public int getTrack()
    {
        return track;
    }

    /**
    The index of the note or of the marker in its track, or -1
    */
    public int getElement()
    {
        return element;
    }

    public boolean isSameAs(PianoRollPart other)
    {
        return kind == other.kind && track == other.track && element == other.element;
    }
}
