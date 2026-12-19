package vsdk.toolkit.media.music.synthesis;

/**
A part of an `FmInstrument` that the user points to: the instrument, one of its
voices, or something inside a voice, as an operator or one of the registers that
the operator has in a chip of the OPL family
*/
public final class FmInstrumentPart
{
    public static final int NONE = -1;
    public static final int TREMOLO_VIBRATO = 0;
    public static final int ATTACK_DECAY = 1;
    public static final int SUSTAIN_RELEASE = 2;
    public static final int WAVEFORM = 3;
    public static final int SCALE = 4;
    public static final int LEVEL = 5;
    /// The registers of an operator
    public static final int FIELDS = 6;

    private static final String[] FIELD_NAMES = {
        "tremoloVibrato", "attackDecay", "sustainRelease", "waveform", "scale", "level"
    };

    private final FmInstrumentSection section;
    private final int voice;
    private final int field;

    /**
    @param inVoice 0 or 1, or NONE for the whole instrument
    @param inField the register of an operator, or NONE
    */
    public FmInstrumentPart(FmInstrumentSection inSection, int inVoice, int inField)
    {
        section = inSection;
        voice = inVoice;
        field = inField;
    }

    public static FmInstrumentPart ofInstrument()
    {
        return new FmInstrumentPart(FmInstrumentSection.INSTRUMENT, NONE, NONE);
    }

    public static String getFieldName(int field)
    {
        return FIELD_NAMES[field];
    }

    /**
    The register with a name, or NONE
    */
    public static int findField(String name)
    {
        for ( int i = 0; i < FIELDS; i++ ) {
            if ( FIELD_NAMES[i].equals(name) ) {
                return i;
            }
        }
        return NONE;
    }

    public FmInstrumentSection getSection()
    {
        return section;
    }

    public int getVoice()
    {
        return voice;
    }

    public int getField()
    {
        return field;
    }

    public boolean isSection(FmInstrumentSection other, int inVoice)
    {
        return section == other && voice == inVoice;
    }

    public boolean isSameAs(FmInstrumentPart other)
    {
        return section == other.section && voice == other.voice && field == other.field;
    }
}
