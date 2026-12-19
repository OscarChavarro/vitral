import { PCM_STREAM_WORKLET_PROCESSOR, type PcmStreamOrder, type PcmStreamStart } from "../sound/PcmStreamMessages.js";
import { MidiThreadEngine } from "./MidiThreadEngine.js";
import type { MidiWorkletOrder } from "./MidiWorkletMessages.js";

/** Where a worker sends its samples, and how many of them in a second. */
export interface MidiWorkerSound {
    readonly port: MessagePort;
    readonly sampleRate: number;
}

/**
A `MidiEngine` whose synthesizer plays in a worker: it has a thread, and so a processor, for itself. The samples go from
it to the thread of the sound through a port, as a stream of PCM, without the thread of the page. The worker starts each
time that the music does, and ends when it stops.
*/
export abstract class MidiWorkerEngine extends MidiThreadEngine {
    private worker: Worker | null = null;

    protected override createNode(context: AudioContext): AudioWorkletNode {
        const node = this.connectNode(context, PCM_STREAM_WORKLET_PROCESSOR, {});
        node.port.onmessage = (event: MessageEvent) => {
            const start = event.data as PcmStreamStart;
            this.markStart(start.stream, start.time);
        };
        const channel = new MessageChannel();
        const source: PcmStreamOrder = { kind: "source", port: channel.port2 };
        node.port.postMessage(source, [channel.port2]);
        this.worker = this.createWorker({ port: channel.port1, sampleRate: context.sampleRate });
        return node;
    }

    /** The worker, with what it plays: it takes the orders of the engine then. */
    protected abstract createWorker(sound: MidiWorkerSound): Worker;

    /** A worker that runs a script, whose errors stop the music. */
    protected startWorker(code: string, name: string): Worker {
        const url = URL.createObjectURL(new Blob([code], { type: "text/javascript" }));
        const worker = new Worker(url, { name });
        URL.revokeObjectURL(url);
        worker.onerror = () => {
            if (this.isCurrent(worker)) {
                this.stop();
            }
        };
        return worker;
    }

    protected isCurrent(worker: Worker): boolean {
        return this.worker === worker;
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
