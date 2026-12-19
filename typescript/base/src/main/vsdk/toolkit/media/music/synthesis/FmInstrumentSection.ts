/**
Port of `vsdk.toolkit.media.music.synthesis.FmInstrumentSection`.

The sections of an `FmInstrument` that an `FmInstrumentPart` names
*/
export enum FmInstrumentSection {
    INSTRUMENT,
    VOICE,
    MODULATOR,
    CARRIER,
    /** How the modulator moves its own phase and the one of the carrier */
    FEEDBACK,
    KEY_OFFSET,
}
