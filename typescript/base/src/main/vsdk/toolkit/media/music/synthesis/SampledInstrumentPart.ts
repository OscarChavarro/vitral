import { SampledInstrumentSection } from "./SampledInstrumentSection.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledInstrumentPart`.

A part of a `SampledInstrument` that the user points to: the instrument, one of its regions or something of a region
*/
export class SampledInstrumentPart {
    public static readonly NONE = -1;

    private static readonly SECTIONS = SampledInstrumentSection.BALANCE + 1;

    private readonly section: SampledInstrumentSection;
    private readonly region: number;

    /**
    @param inRegion the index of the region, or NONE for the whole instrument
    */
    public constructor(inSection: SampledInstrumentSection, inRegion: number) {
        this.section = inSection;
        this.region = inRegion;
    }

    public static ofInstrument(): SampledInstrumentPart {
        return new SampledInstrumentPart(SampledInstrumentSection.INSTRUMENT, SampledInstrumentPart.NONE);
    }

    /**
    The part of a number of `getNumber`
    */
    public static ofNumber(number: number): SampledInstrumentPart {
        return new SampledInstrumentPart(
            number % SampledInstrumentPart.SECTIONS,
            Math.trunc(number / SampledInstrumentPart.SECTIONS) - 1,
        );
    }

    /**
    A number for each part, which is 0 for the whole instrument
    */
    public getNumber(): number {
        return (this.region + 1) * SampledInstrumentPart.SECTIONS + this.section;
    }

    public getSection(): SampledInstrumentSection {
        return this.section;
    }

    public getRegion(): number {
        return this.region;
    }

    public isSameAs(other: SampledInstrumentPart): boolean {
        return this.section === other.section && this.region === other.region;
    }
}
