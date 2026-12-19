/**
Port of `vsdk.toolkit.media.music.synthesis.SampledInstrumentSection`.

The sections of a `SampledInstrument` that a `SampledInstrumentPart` names
*/
export enum SampledInstrumentSection {
    INSTRUMENT,
    /** A sound of the instrument, with all that it has */
    REGION,
    /** The pitch that was recorded */
    ROOT,
    SAMPLES,
    RATE,
    LOOP,
    ENVELOPE,
    TREMOLO,
    VIBRATO,
    /** The keys that play the region */
    KEYS,
    SCALE,
    BALANCE,
}
