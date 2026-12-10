import { DmxOplOperator } from "./DmxOplOperator.js";

/**
A voice of an instrument of DMX: the two operators of a channel of the OPL chip, the feedback and connection of the
channel, and the offset of its notes

Without arguments, a silent voice, for the lists.
*/
export class DmxOplVoice {
    private readonly modulator: DmxOplOperator;
    private readonly feedback: number;
    private readonly carrier: DmxOplOperator;
    private readonly baseNoteOffset: number;

    public constructor(
        inModulator: DmxOplOperator = new DmxOplOperator(),
        inFeedback = 0,
        inCarrier: DmxOplOperator = new DmxOplOperator(),
        inBaseNoteOffset = 0,
    ) {
        this.modulator = inModulator;
        this.feedback = inFeedback;
        this.carrier = inCarrier;
        this.baseNoteOffset = inBaseNoteOffset;
    }

    public getModulator(): DmxOplOperator {
        return this.modulator;
    }

    /**
    The register 0xC0 of the channel: the feedback and the connection of the operators
    */
    public getFeedback(): number {
        return this.feedback;
    }

    public getCarrier(): DmxOplOperator {
        return this.carrier;
    }

    /**
    The semitones added to the notes played with the voice (signed)
    */
    public getBaseNoteOffset(): number {
        return this.baseNoteOffset;
    }
}
