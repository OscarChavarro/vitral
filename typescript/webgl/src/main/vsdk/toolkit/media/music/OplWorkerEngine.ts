import type { FmInstrumentBank, MidiSequence } from "@vitral/base";
import { PCM_STREAM_WORKLET_PROCESSOR, type PcmStreamOrder, type PcmStreamStart } from "../sound/PcmStreamMessages.js";
import { MidiWorkletEngine } from "./MidiWorkletEngine.js";
import type { MidiWorkletOptions, MidiWorkletOrder } from "./MidiWorkletMessages.js";
import { OPL_WORKER_CODE } from "./OplWorkerCode.js";

/** What the worker plays, and where it sends the samples. */
export interface OplWorkerMusic extends MidiWorkletOptions {
    readonly port: MessagePort;
    readonly sampleRate: number;
}

/**
The `MidiEngine` of an `OplSynthesizer` that plays in a worker (`OplWorker`): the emulated chip has a thread, and so a
processor, for itself. The samples go from it to the thread of the sound through a port, as a stream of PCM, without the
thread of the page. The worker starts each time that the music does, and ends when it stops.
*/
export class OplWorkerEngine extends MidiWorkletEngine {
    private worker: Worker | null = null;

    public constructor(sequence: MidiSequence, bank: FmInstrumentBank) {
        super(sequence, bank);
    }

    public static isAvailable(): boolean {
        return OPL_WORKER_CODE !== "" && typeof Worker !== "undefined";
    }

    protected override createNode(context: AudioContext): AudioWorkletNode {
        const node = this.connectNode(context, PCM_STREAM_WORKLET_PROCESSOR);
        node.port.onmessage = (event: MessageEvent) => {
            const start = event.data as PcmStreamStart;
            this.markStart(start.stream, start.time);
        };
        const channel = new MessageChannel();
        const source: PcmStreamOrder = { kind: "source", port: channel.port2 };
        node.port.postMessage(source, [channel.port2]);
        this.worker = this.createWorker({
            ...this.options,
            port: channel.port1,
            sampleRate: context.sampleRate,
        });
        return node;
    }

    private createWorker(music: OplWorkerMusic): Worker {
        const url = URL.createObjectURL(new Blob([OPL_WORKER_CODE], { type: "text/javascript" }));
        const worker = new Worker(url, { name: "OplSynthesizer" });
        URL.revokeObjectURL(url);
        worker.onerror = () => {
            if (this.worker === worker) {
                this.stop();
            }
        };
        worker.postMessage(music, [music.port]);
        return worker;
    }

    protected override send(order: MidiWorkletOrder): void {
        this.worker?.postMessage(order);
    }

    protected override end(node: AudioWorkletNode): void {
        const order: PcmStreamOrder = { kind: "stop" };
        node.port.postMessage(order);
        this.worker?.terminate();
        this.worker = null;
    }
}
