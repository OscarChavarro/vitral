import {
    type FmInstrumentBank,
    FmSynthesizer,
    type MidiEngine,
    type MidiLiveEngine,
    MidiLiveSynthesizer,
    type MidiOutput,
    MidiSequencer,
    type MidiSequence,
} from "@vitral/base";
import { WebAudioSoundDevice } from "../sound/WebAudioSoundDevice.js";
import { MidiLiveWorkletEngine } from "./MidiLiveWorkletEngine.js";
import { MidiWorkletContext } from "./MidiWorkletContext.js";
import { MidiWorkletEngine } from "./MidiWorkletEngine.js";

/**
The `FmSynthesizer` in the page as an output of a `MidiPlayer`. It plays in the thread of the sound
(`MidiWorkletEngine`), in every browser that has audio worklets; they need HTTPS, and the pages of plain HTTP play it in
the main thread, with a `WebAudioSoundDevice`.
*/
export class FmMidiOutput implements MidiOutput {
    public static readonly NAME = "FM synthesizer";

    public constructor(private readonly bank: FmInstrumentBank) {}

    public getName(): string {
        return FmMidiOutput.NAME;
    }

    public createEngine(sequence: MidiSequence): MidiEngine {
        return MidiWorkletContext.isAvailable()
            ? new MidiWorkletEngine(sequence, this.bank)
            : new MidiSequencer(sequence, new FmSynthesizer(this.bank), new WebAudioSoundDevice());
    }

    /** What plays the notes of the moment in this output, silent yet */
    public createLiveEngine(): MidiLiveEngine {
        return MidiWorkletContext.isAvailable()
            ? new MidiLiveWorkletEngine(this.bank)
            : new MidiLiveSynthesizer(new FmSynthesizer(this.bank), new WebAudioSoundDevice());
    }
}
