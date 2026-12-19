package vsdk.toolkit.media.music.synthesis;

/**
The sections of an `FmInstrument` that an `FmInstrumentPart` names
*/
public enum FmInstrumentSection
{
    INSTRUMENT,
    VOICE,
    MODULATOR,
    CARRIER,
    /** How the modulator moves its own phase and the one of the carrier */
    FEEDBACK,
    KEY_OFFSET
}
