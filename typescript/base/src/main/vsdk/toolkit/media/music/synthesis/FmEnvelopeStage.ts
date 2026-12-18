/**
Port of `vsdk.toolkit.media.music.synthesis.FmEnvelopeStage`.

Where the sound of an operator is in its `FmEnvelope`
*/
export enum FmEnvelopeStage {
    ATTACK,

    DECAY,

    SUSTAIN,

    RELEASE,
    /** It is not heard */
    OFF,
}
