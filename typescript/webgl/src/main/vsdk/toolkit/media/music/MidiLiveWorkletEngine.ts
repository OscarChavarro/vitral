import type { FmInstrumentBank } from "@vitral/base";
import { MidiLiveThreadEngine } from "./MidiLiveThreadEngine.js";
import {
    MIDI_LIVE_WORKLET_PROCESSOR,
    MidiWorkletBanks,
    type MidiLiveWorkletOptions,
    type MidiLiveWorkletWave,
} from "./MidiWorkletMessages.js";

/** The `MidiLiveEngine` of an `FmSynthesizer` that plays in the thread of the sound (`MidiLiveWorkletProcessor`). */
export class MidiLiveWorkletEngine extends MidiLiveThreadEngine {
    private readonly options: MidiLiveWorkletOptions;

    public constructor(bank: FmInstrumentBank) {
        super();
        this.options = { bank: MidiWorkletBanks.toMessage(bank) };
    }

    protected override createNode(context: AudioContext): AudioWorkletNode {
        const node = this.connectNode(context, MIDI_LIVE_WORKLET_PROCESSOR, this.options);
        node.port.onmessage = (event: MessageEvent) => this.keep(event.data as MidiLiveWorkletWave);
        return node;
    }
}
