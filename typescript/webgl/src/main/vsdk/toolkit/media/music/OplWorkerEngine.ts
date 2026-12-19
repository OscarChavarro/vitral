import type { FmInstrumentBank, MidiSequence } from "@vitral/base";
import { MidiWorkerEngine, type MidiWorkerSound } from "./MidiWorkerEngine.js";
import { type MidiWorkletBank, MidiWorkletBanks, type MidiWorkletOptions } from "./MidiWorkletMessages.js";
import { OPL_WORKER_CODE } from "./OplWorkerCode.js";

/** What the worker plays, and where it sends the samples. */
export interface OplWorkerMusic extends MidiWorkletOptions, MidiWorkerSound {}

/** The `MidiEngine` of an `OplSynthesizer`, the emulated chip, that plays in a worker (`OplWorker`). */
export class OplWorkerEngine extends MidiWorkerEngine {
    private readonly bank: MidiWorkletBank;

    public constructor(sequence: MidiSequence, bank: FmInstrumentBank) {
        super(sequence);
        this.bank = MidiWorkletBanks.toMessage(bank);
    }

    public static isAvailable(): boolean {
        return OPL_WORKER_CODE !== "" && typeof Worker !== "undefined";
    }

    protected override createWorker(sound: MidiWorkerSound): Worker {
        const worker = this.startWorker(OPL_WORKER_CODE, "OplSynthesizer");
        const music: OplWorkerMusic = { ...sound, sequence: this.sequence, bank: this.bank };
        worker.postMessage(music, [music.port]);
        return worker;
    }
}
