package vsdk.toolkit.media.music;

/**
What a CONTROL_CHANGE of a `MidiEvent` changes in its channel, with the number
that General MIDI gives it. The event keeps the number of the ones that are
OTHER (its first data number).
*/
public enum MidiEventController
{
    BANK(0, "bank"),
    MODULATION(1, "modulation"),
    VOLUME(7, "volume"),
    /** From 0 (left) to 127 (right) */
    PAN(10, "pan"),
    /** A part of the volume, for the changes inside a music */
    EXPRESSION(11, "expression"),
    BANK_LOW_BITS(32, "bank, low bits"),
    SUSTAIN_PEDAL(64, "sustain pedal"),
    SOFT_PEDAL(67, "soft pedal"),
    REVERB(91, "reverb"),
    CHORUS(93, "chorus"),
    ALL_SOUNDS_OFF(120, "all sounds off"),
    RESET_ALL(121, "reset all controllers"),
    ALL_NOTES_OFF(123, "all notes off"),
    MONO(126, "mono"),
    POLY(127, "poly"),
    /** Any other controller */
    OTHER(-1, "controller"),
    /** The event does not change a controller */
    NONE(-1, "");

    private final int number;
    private final String label;

    MidiEventController(int inNumber, String inLabel)
    {
        number = inNumber;
        label = inLabel;
    }

    /**
    The first data number of its events, or -1 for OTHER and NONE
    */
    public int getNumber()
    {
        return number;
    }

    /**
    Its name in words
    */
    public String getLabel()
    {
        return label;
    }

    /**
    The controller of the first data number of an event, or OTHER
    */
    public static MidiEventController ofNumber(int number)
    {
        final MidiEventController[] controllers = values();
        for ( int i = 0; i < controllers.length; i++ ) {
            if ( controllers[i].number == number ) {
                return controllers[i];
            }
        }
        return OTHER;
    }
}
