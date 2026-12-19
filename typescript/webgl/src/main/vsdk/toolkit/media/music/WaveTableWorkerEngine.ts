import type { MidiSequence } from "@vitral/base";
import { MidiWorkerEngine, type MidiWorkerSound } from "./MidiWorkerEngine.js";
import { WaveTableBanks, type WaveTableMusic } from "./WaveTableMessages.js";
import type { WaveTablePatches } from "./WaveTablePatches.js";
import { WAVE_TABLE_WORKER_CODE } from "./WaveTableWorkerCode.js";

/**
The `MidiEngine` of FluidSynth, which plays in a worker (`WaveTableWorker`) the patches of a music. The music starts
when its patches are there.
*/
export class WaveTableWorkerEngine extends MidiWorkerEngine {
    /**
    @param module the address of the script of the module of FluidSynth
    @param failed is told why the patches of the music can not be played
    */
    public constructor(
        private readonly music: MidiSequence,
        private readonly patches: WaveTablePatches,
        private readonly module: string,
        private readonly failed: (error: unknown) => void,
    ) {
        super(music);
    }

    public static isAvailable(): boolean {
        return WAVE_TABLE_WORKER_CODE !== "" && typeof Worker !== "undefined" && typeof WebAssembly !== "undefined";
    }

    protected override createWorker(sound: MidiWorkerSound): Worker {
        const worker = this.startWorker(WAVE_TABLE_WORKER_CODE, "FluidSynth");
        const music: WaveTableMusic = {
            ...sound,
            sequence: this.sequence,
            module: new URL(this.module, document.baseURI).href,
        };
        worker.postMessage(music, [music.port]);
        this.patches.load(this.music).then(
            (bank) => {
                if (this.isCurrent(worker)) {
                    worker.postMessage(WaveTableBanks.toMessage(bank));
                }
            },
            (error: unknown) => {
                if (this.isCurrent(worker)) {
                    this.stop();
                    this.failed(error);
                }
            },
        );
        return worker;
    }
}
