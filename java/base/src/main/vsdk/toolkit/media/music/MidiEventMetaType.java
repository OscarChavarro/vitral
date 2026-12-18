package vsdk.toolkit.media.music;

/**
What a meta event of a `MidiEvent` says. The event keeps the number of the ones
that are OTHER (`MidiEvent.getMetaNumber`).
*/
public enum MidiEventMetaType
{
    /** The name of its track, as a text */
    TRACK_NAME(0x03),
    /** The last event of each track */
    END_OF_TRACK(0x2F),
    /** The microseconds of a quarter note from its tick on */
    TEMPO(0x51),
    /** Any other type: texts, time signatures, key signatures... */
    OTHER(-1),
    /** The event is not a meta one */
    NONE(-1);

    private final int number;

    MidiEventMetaType(int inNumber)
    {
        number = inNumber;
    }

    /**
    The number in the file, or -1 for OTHER and NONE
    */
    public int getNumber()
    {
        return number;
    }

    /**
    The type of a number of a file, or OTHER
    */
    public static MidiEventMetaType ofNumber(int number)
    {
        final MidiEventMetaType[] types = values();
        for ( int i = 0; i < types.length; i++ ) {
            if ( types[i].number == number ) {
                return types[i];
            }
        }
        return OTHER;
    }
}
