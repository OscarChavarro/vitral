/**
Port of `vsdk.toolkit.media.music.synthesis.OplRegisterText`.

Tells in words what the registers of the chips of the OPL family say, such as "0x21: factor 1, held", for the tools
that show the bytes of an instrument; `OplRegisters` converts the same registers to the model.
*/
export class OplRegisterText {
    private static readonly FACTORS = [
        "0.5",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "10",
        "10",
        "12",
        "12",
        "15",
        "15",
    ];
    private static readonly SCALINGS = [
        "the same in every octave",
        "-3 dB in each octave",
        "-1.5 dB in each octave",
        "-6 dB in each octave",
    ];
    private static readonly WAVEFORMS = [
        "sine",
        "half sine",
        "absolute sine",
        "quarter sine",
        "double sine",
        "double absolute sine",
        "square",
        "logarithmic sawtooth",
    ];
    private static readonly HUNDREDTHS_OF_LEVEL = 75;

    private constructor() {}

    /**
    A byte and what it says, such as "0x21: held"
    */
    public static withByte(value: number, text: string): string {
        return "0x" + (value & 0xff).toString(16).toUpperCase().padStart(2, "0") + ": " + text;
    }

    /**
    The register at 0x20: the times of the frequency, whether the sound stays while the key is pressed, the tremolo,
    the vibrato, and whether the rates of the envelope grow much with the pitch
    */
    public static describeFlags(flags: number): string {
        return (
            "factor " +
            OplRegisterText.FACTORS[flags & 0x0f] +
            ((flags & 0x20) !== 0 ? ", held" : ", not held") +
            ((flags & 0x80) !== 0 ? ", tremolo" : "") +
            ((flags & 0x40) !== 0 ? ", vibrato" : "") +
            ((flags & 0x10) !== 0 ? ", rates by pitch" : "")
        );
    }

    /**
    The register at 0x60
    */
    public static describeAttackAndDecay(attackAndDecay: number): string {
        return "attack " + ((attackAndDecay >> 4) & 0x0f) + ", decay " + (attackAndDecay & 0x0f);
    }

    /**
    The register at 0x80: the sustain level, under the maximum, and the rate of the release
    */
    public static describeSustainAndRelease(sustainAndRelease: number): string {
        const sustain = (sustainAndRelease >> 4) & 0x0f;
        return (
            "sustain " +
            (sustain === 0 ? "0" : "-" + (sustain === 0x0f ? 93 : 3 * sustain)) +
            " dB, release " +
            (sustainAndRelease & 0x0f)
        );
    }

    /**
    The register at 0xE0
    */
    public static describeWaveform(waveform: number): string {
        return OplRegisterText.WAVEFORMS[waveform & 0x07]!;
    }

    /**
    The high bits of the register at 0x40: how the level falls with the pitch
    */
    public static describeScaling(levels: number): string {
        return OplRegisterText.SCALINGS[(levels >> 6) & 0x03]!;
    }

    /**
    The low bits of the register at 0x40, such as "-12.75 dB"
    */
    public static describeLevel(levels: number): string {
        const hundredths = (levels & 0x3f) * OplRegisterText.HUNDREDTHS_OF_LEVEL;
        if (hundredths === 0) {
            return "0 dB";
        }
        const rest = hundredths % 100;
        return "-" + Math.trunc(hundredths / 100) + (rest === 0 ? "" : rest === 50 ? ".5" : "." + rest) + " dB";
    }

    /**
    The register at 0xC0: what the modulator does, and how much it moves its own phase
    */
    public static describeConnection(connection: number): string {
        return (
            ((connection & 0x01) !== 0 ? "both operators heard" : "the modulator moves the carrier") +
            ", feedback " +
            ((connection >> 1) & 0x07)
        );
    }
}
