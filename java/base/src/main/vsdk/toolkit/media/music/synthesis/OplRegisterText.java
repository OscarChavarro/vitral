package vsdk.toolkit.media.music.synthesis;

/**
Tells in words what the registers of the chips of the OPL family say, such as "0x21: factor 1, held", for the tools
that show the bytes of an instrument; `OplRegisters` converts the same registers to the model.
*/
public final class OplRegisterText
{
    /// BORROW: constant.
    private static final String[] FACTORS = { "0.5", "1", "2", "3", "4", "5", "6", "7",
                                              "8", "9", "10", "10", "12", "12", "15", "15" };
    /// BORROW: constant.
    private static final String[] SCALINGS = { "the same in every octave", "-3 dB in each octave",
                                               "-1.5 dB in each octave", "-6 dB in each octave" };
    /// BORROW: constant.
    private static final String[] WAVEFORMS = { "sine", "half sine", "absolute sine", "quarter sine",
                                                "double sine", "double absolute sine", "square",
                                                "logarithmic sawtooth" };
    private static final int HUNDREDTHS_OF_LEVEL = 75;

    private OplRegisterText()
    {
    }

    /**
    A byte and what it says, such as "0x21: held"
    */
    public static String withByte(int value, String text)
    {
        return String.format("0x%02X", value & 0xFF) + ": " + text;
    }

    /**
    The register at 0x20: the times of the frequency, whether the sound stays while the key is pressed, the tremolo,
    the vibrato, and whether the rates of the envelope grow much with the pitch
    */
    public static String describeFlags(int flags)
    {
        return "factor " + FACTORS[flags & 0x0F] + ((flags & 0x20) != 0 ? ", held" : ", not held") +
            ((flags & 0x80) != 0 ? ", tremolo" : "") + ((flags & 0x40) != 0 ? ", vibrato" : "") +
            ((flags & 0x10) != 0 ? ", rates by pitch" : "");
    }

    /**
    The register at 0x60
    */
    public static String describeAttackAndDecay(int attackAndDecay)
    {
        return "attack " + ((attackAndDecay >> 4) & 0x0F) + ", decay " + (attackAndDecay & 0x0F);
    }

    /**
    The register at 0x80: the sustain level, under the maximum, and the rate of the release
    */
    public static String describeSustainAndRelease(int sustainAndRelease)
    {
        final int sustain = (sustainAndRelease >> 4) & 0x0F;
        return "sustain " + (sustain == 0 ? "0" : "-" + (sustain == 0x0F ? 93 : 3 * sustain)) + " dB, release " +
            (sustainAndRelease & 0x0F);
    }

    /**
    The register at 0xE0
    */
    public static String describeWaveform(int waveform)
    {
        return WAVEFORMS[waveform & 0x07];
    }

    /**
    The high bits of the register at 0x40: how the level falls with the pitch
    */
    public static String describeScaling(int levels)
    {
        return SCALINGS[(levels >> 6) & 0x03];
    }

    /**
    The low bits of the register at 0x40, such as "-12.75 dB"
    */
    public static String describeLevel(int levels)
    {
        final int hundredths = (levels & 0x3F) * HUNDREDTHS_OF_LEVEL;
        if ( hundredths == 0 ) {
            return "0 dB";
        }
        final int rest = hundredths % 100;
        return "-" + hundredths / 100 + (rest == 0 ? "" : rest == 50 ? ".5" : "." + rest) + " dB";
    }

    /**
    The register at 0xC0: what the modulator does, and how much it moves its own phase
    */
    public static String describeConnection(int connection)
    {
        return ((connection & 0x01) != 0 ? "both operators heard" : "the modulator moves the carrier") +
            ", feedback " + ((connection >> 1) & 0x07);
    }
}
