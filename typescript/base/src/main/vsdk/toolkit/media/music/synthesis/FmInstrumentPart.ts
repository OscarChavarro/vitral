import { FmInstrumentSection } from "./FmInstrumentSection.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmInstrumentPart`.

A part of an `FmInstrument` that the user points to: the instrument, one of its
voices, or something inside a voice, as an operator or one of the registers that
the operator has in a chip of the OPL family
*/
export class FmInstrumentPart {
    public static readonly NONE = -1;
    public static readonly TREMOLO_VIBRATO = 0;
    public static readonly ATTACK_DECAY = 1;
    public static readonly SUSTAIN_RELEASE = 2;
    public static readonly WAVEFORM = 3;
    public static readonly SCALE = 4;
    public static readonly LEVEL = 5;
    /// The registers of an operator
    public static readonly FIELDS = 6;

    private static readonly FIELD_NAMES = [
        "tremoloVibrato",
        "attackDecay",
        "sustainRelease",
        "waveform",
        "scale",
        "level",
    ];

    private readonly section: FmInstrumentSection;
    private readonly voice: number;
    private readonly field: number;

    /**
    @param inVoice 0 or 1, or FmInstrumentPart.NONE for the whole instrument
    @param inField the register of an operator, or FmInstrumentPart.NONE
    */
    public constructor(inSection: FmInstrumentSection, inVoice: number, inField: number) {
        this.section = inSection;
        this.voice = inVoice;
        this.field = inField;
    }

    public static ofInstrument(): FmInstrumentPart {
        return new FmInstrumentPart(FmInstrumentSection.INSTRUMENT, FmInstrumentPart.NONE, FmInstrumentPart.NONE);
    }

    public static getFieldName(field: number): string {
        return FmInstrumentPart.FIELD_NAMES[field]!;
    }

    /**
    The register with a name, or FmInstrumentPart.NONE
    */
    public static findField(name: string): number {
        for (let i = 0; i < FmInstrumentPart.FIELDS; i++) {
            if (FmInstrumentPart.FIELD_NAMES[i] === name) {
                return i;
            }
        }
        return FmInstrumentPart.NONE;
    }

    public getSection(): FmInstrumentSection {
        return this.section;
    }

    public getVoice(): number {
        return this.voice;
    }

    public getField(): number {
        return this.field;
    }

    public isSection(other: FmInstrumentSection, inVoice: number): boolean {
        return this.section === other && this.voice === inVoice;
    }

    public isSameAs(other: FmInstrumentPart): boolean {
        return this.section === other.section && this.voice === other.voice && this.field === other.field;
    }
}
