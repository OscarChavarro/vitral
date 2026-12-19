import type { FmInstrumentBank, MidiSequence } from "@vitral/base";
import { MidiThreadEngine } from "./MidiThreadEngine.js";
import {
    MIDI_WORKLET_PROCESSOR,
    type MidiWorkletBank,
    MidiWorkletBanks,
    type MidiWorkletOptions,
    type MidiWorkletStart,
} from "./MidiWorkletMessages.js";

/** The `MidiEngine` of an `FmSynthesizer` that plays in the thread of the sound (`MidiWorkletProcessor`). */
export class MidiWorkletEngine extends MidiThreadEngine {
    private readonly bank: MidiWorkletBank;

    public constructor(sequence: MidiSequence, bank: FmInstrumentBank) {
        super(sequence);
        this.bank = MidiWorkletBanks.toMessage(bank);
    }

    protected override createNode(context: AudioContext): AudioWorkletNode {
        const options: MidiWorkletOptions = { sequence: this.sequence, bank: this.bank };
        const node = this.connectNode(context, MIDI_WORKLET_PROCESSOR, options);
        node.port.onmessage = (event: MessageEvent) => {
            const start = event.data as MidiWorkletStart;
            this.markStart(start.play, start.time);
        };
        return node;
    }
}
