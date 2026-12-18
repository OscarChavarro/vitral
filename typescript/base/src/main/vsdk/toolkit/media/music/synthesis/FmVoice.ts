import type { FmOperator } from "./FmOperator.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.FmVoice`.

A voice of an `FmInstrument`: two operators, a modulator that moves the phase of
a carrier, which is the one heard (frequency modulation), or both heard at once
*/
export class FmVoice {
    /// The strongest feedback
    public static readonly LAST_FEEDBACK = 7;
    private readonly modulator: FmOperator;
    private readonly carrier: FmOperator;
    private readonly feedback: number;
    private readonly additive: boolean;
    private readonly keyOffset: number;

    /**
    @param inFeedback how much the modulator moves its own phase: 0 for nothing, and then twice in each step
    @param inAdditive whether both operators are heard, and the first one does not modulate the second one
    @param inKeyOffset the semitones from the key of the note to the one that sounds
    */
    public constructor(
        inModulator: FmOperator,
        inCarrier: FmOperator,
        inFeedback: number,
        inAdditive: boolean,
        inKeyOffset: number,
    ) {
        this.modulator = inModulator;
        this.carrier = inCarrier;
        this.feedback = inFeedback;
        this.additive = inAdditive;
        this.keyOffset = inKeyOffset;
    }

    public getModulator(): FmOperator {
        return this.modulator;
    }

    public getCarrier(): FmOperator {
        return this.carrier;
    }

    public getFeedback(): number {
        return this.feedback;
    }

    public isAdditive(): boolean {
        return this.additive;
    }

    public getKeyOffset(): number {
        return this.keyOffset;
    }
}
