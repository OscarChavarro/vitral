import type { MidiEngine, MidiOutput, MidiSequence } from "@vitral/base";
import { MidiWorkletContext } from "./MidiWorkletContext.js";
import type { WaveTablePatches } from "./WaveTablePatches.js";
import { WaveTableWorkerEngine } from "./WaveTableWorkerEngine.js";

/**
FluidSynth with recorded instruments, such as the patches of the Gravis UltraSound, as an output of a `MidiPlayer`. It
plays in a worker, whose samples need an audio worklet to be heard: the pages of plain HTTP do not have this output.

The module of FluidSynth is a file of the host, which serves it at `MODULE_URL` unless it says another address.
*/
export class WaveTableMidiOutput implements MidiOutput {
    public static readonly NAME = "Software wave table synthesis";
    public static readonly MODULE_URL = "/wasm/fluidsynth/fluidsynth.js";

    public constructor(
        private readonly patches: WaveTablePatches,
        private readonly failed: (error: unknown) => void = () => undefined,
        private readonly module: string = WaveTableMidiOutput.MODULE_URL,
    ) {}

    public static isAvailable(): boolean {
        return MidiWorkletContext.isAvailable() && WaveTableWorkerEngine.isAvailable();
    }

    public getName(): string {
        return WaveTableMidiOutput.NAME;
    }

    public createEngine(sequence: MidiSequence): MidiEngine {
        return new WaveTableWorkerEngine(sequence, this.patches, this.module, this.failed);
    }
}
