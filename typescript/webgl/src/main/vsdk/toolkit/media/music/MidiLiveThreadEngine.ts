import { type MidiEvent, MidiLiveSynthesizer, type MidiLiveEngine } from "@vitral/base";
import { MidiWorkletContext } from "./MidiWorkletContext.js";
import type { MidiLiveWorkletOrder, MidiLiveWorkletWave } from "./MidiWorkletMessages.js";

/**
A `MidiLiveEngine` whose synthesizer plays out of the thread of the page, and sounds in a node of the `AudioContext`,
from the first message until it stops. The messages that come before the node is ready wait for it.
*/
export abstract class MidiLiveThreadEngine implements MidiLiveEngine {
    private static readonly STEREO = 2;

    private playing = false;
    private node: AudioWorkletNode | null = null;
    private waiting: MidiLiveWorkletOrder[] = [];
    /** The last samples, around `nextFrame`, where the next one goes */
    private readonly wave = new Float32Array(MidiLiveSynthesizer.WAVE_FRAMES);
    private nextFrame = 0;
    private sampleRate = MidiLiveSynthesizer.SAMPLE_RATE;

    public processEvent(event: MidiEvent): void {
        if (!this.playing) {
            this.playing = true;
            void this.start();
        }
        const order: MidiLiveWorkletOrder = {
            kind: "event",
            status: event.getCommand().getStatus(),
            channel: event.getChannel(),
            first: event.getData(0),
            second: event.getDataCount() > 1 ? event.getData(1) : 0,
        };
        if (this.node === null) {
            this.waiting.push(order);
        } else {
            this.send(order);
        }
    }

    private async start(): Promise<void> {
        try {
            const context = await MidiWorkletContext.acquire();
            // It was stopped while the processor was loaded, and perhaps played again
            if (!this.playing || this.node !== null) {
                return;
            }
            this.node = this.createNode(context);
            this.waiting.forEach((order) => this.send(order));
            this.waiting = [];
        } catch {
            this.stop();
        }
    }

    /** What plays the notes until `end`: it takes the orders of `send`, and gives to `keep` the wave that it makes. */
    protected abstract createNode(context: AudioContext): AudioWorkletNode;

    protected connectNode(context: AudioContext, processor: string, options: object): AudioWorkletNode {
        const node = new AudioWorkletNode(context, processor, {
            numberOfInputs: 0,
            outputChannelCount: [MidiLiveThreadEngine.STEREO],
            processorOptions: options,
        });
        node.onprocessorerror = () => {
            if (this.node === node) {
                this.stop();
            }
        };
        node.connect(context.destination);
        return node;
    }

    protected send(order: MidiLiveWorkletOrder): void {
        this.node?.port.postMessage(order);
    }

    /** The end of what `createNode` made. */
    protected end(_node: AudioWorkletNode): void {
        this.send({ kind: "stop" });
    }

    protected keep(wave: MidiLiveWorkletWave): void {
        this.sampleRate = wave.sampleRate;
        for (const sample of wave.samples) {
            this.wave[this.nextFrame] = sample;
            this.nextFrame = (this.nextFrame + 1) % this.wave.length;
        }
    }

    public stop(): void {
        if (!this.playing) {
            return;
        }
        this.playing = false;
        this.waiting = [];
        this.wave.fill(0.0);
        if (this.node !== null) {
            this.end(this.node);
            this.node.disconnect();
        }
        this.node = null;
        MidiWorkletContext.release();
    }

    public readWave(samples: number[]): void {
        const size = this.wave.length;
        for (let i = 0; i < samples.length; i++) {
            const age = samples.length - i;
            samples[i] = age > size ? 0.0 : this.wave[(this.nextFrame + size - age) % size]!;
        }
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }
}
