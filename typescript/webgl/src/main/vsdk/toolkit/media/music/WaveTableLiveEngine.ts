import type { SampledInstrument } from "@vitral/base";
import { PCM_STREAM_WORKLET_PROCESSOR, type PcmStreamOrder } from "../sound/PcmStreamMessages.js";
import { MidiLiveThreadEngine } from "./MidiLiveThreadEngine.js";
import type { MidiLiveWorkletOrder, MidiLiveWorkletWave } from "./MidiWorkletMessages.js";
import { WaveTableBanks, type WaveTableInstrument, type WaveTableLive } from "./WaveTableMessages.js";
import { WaveTableMidiOutput } from "./WaveTableMidiOutput.js";
import { WAVE_TABLE_WORKER_CODE } from "./WaveTableWorkerCode.js";

/**
The `MidiLiveEngine` of FluidSynth, which plays in a worker (`WaveTableWorker`) the recorded instruments that it has:
they can come at any moment, also while it plays.
*/
export class WaveTableLiveEngine extends MidiLiveThreadEngine {
    private readonly instruments: WaveTableInstrument[] = [];
    private worker: Worker | null = null;

    /**
    @param module the address of the script of the module of FluidSynth
    @param failed is told why the notes can not be played
    */
    public constructor(
        private readonly failed: (error: unknown) => void = () => undefined,
        private readonly module: string = WaveTableMidiOutput.MODULE_URL,
    ) {
        super();
    }

    /** Adds an instrument, which some programs and some keys of the percussion play from now on. */
    public addInstrument(
        instrument: SampledInstrument,
        programs: readonly number[],
        percussions: readonly number[],
    ): void {
        const added = WaveTableBanks.toInstrument(instrument, programs, percussions);
        this.instruments.push(added);
        this.worker?.postMessage(added);
    }

    protected override createNode(context: AudioContext): AudioWorkletNode {
        const node = this.connectNode(context, PCM_STREAM_WORKLET_PROCESSOR, {});
        const channel = new MessageChannel();
        const source: PcmStreamOrder = { kind: "source", port: channel.port2 };
        node.port.postMessage(source, [channel.port2]);
        const url = URL.createObjectURL(new Blob([WAVE_TABLE_WORKER_CODE], { type: "text/javascript" }));
        const worker = new Worker(url, { name: "FluidSynth" });
        URL.revokeObjectURL(url);
        worker.onmessage = (event: MessageEvent) => this.keep(event.data as MidiLiveWorkletWave);
        worker.onerror = (event) => {
            if (this.worker === worker) {
                this.stop();
                this.failed(new Error(event.message));
            }
        };
        const live: WaveTableLive = {
            kind: "live",
            port: channel.port1,
            sampleRate: context.sampleRate,
            module: new URL(this.module, document.baseURI).href,
        };
        worker.postMessage(live, [live.port]);
        this.instruments.forEach((instrument) => worker.postMessage(instrument));
        this.worker = worker;
        return node;
    }

    protected override send(order: MidiLiveWorkletOrder): void {
        this.worker?.postMessage(order);
    }

    protected override end(node: AudioWorkletNode): void {
        const order: PcmStreamOrder = { kind: "stop" };
        node.port.postMessage(order);
        this.worker?.terminate();
        this.worker = null;
    }
}
