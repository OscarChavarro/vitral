import {
    type FmInstrumentBank,
    type MidiEngine,
    type MidiOutput,
    MidiSequencer,
    type MidiSequence,
    OplSynthesizer,
} from "@vitral/base";
import { WebAudioSoundDevice } from "../sound/WebAudioSoundDevice.js";
import { MidiWorkletContext } from "./MidiWorkletContext.js";
import { OplWorkerEngine } from "./OplWorkerEngine.js";

/**
The `OplSynthesizer`, the chip of the sound cards made by software, as an output of a `MidiPlayer`. It plays in a worker
(`OplWorkerEngine`) in every browser that has audio worklets; they need HTTPS, and the pages of plain HTTP play it in the
main thread, with a `WebAudioSoundDevice`.
*/
export class OplMidiOutput implements MidiOutput {
    public static readonly NAME = "Software OPL2/OPL3 FM synthesis";

    public constructor(private readonly bank: FmInstrumentBank) {}

    public getName(): string {
        return OplMidiOutput.NAME;
    }

    public createEngine(sequence: MidiSequence): MidiEngine {
        return MidiWorkletContext.isAvailable() && OplWorkerEngine.isAvailable()
            ? new OplWorkerEngine(sequence, this.bank)
            : new MidiSequencer(sequence, new OplSynthesizer(this.bank), new WebAudioSoundDevice());
    }
}
