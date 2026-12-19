import { type FmInstrumentBank, type MidiEvent, MidiLiveSynthesizer, type MidiLiveEngine } from "@vitral/base";
import { MidiWorkletContext } from "./MidiWorkletContext.js";
import {
    MIDI_LIVE_WORKLET_PROCESSOR,
    MidiWorkletBanks,
    type MidiLiveWorkletOptions,
    type MidiLiveWorkletOrder,
    type MidiLiveWorkletWave,
} from "./MidiWorkletMessages.js";

/**
The `MidiLiveEngine` of an `FmSynthesizer` that plays in the thread of the sound (`MidiLiveWorkletProcessor`), from the
first message until it stops. The messages that come before the processor is ready wait for it.
*/
export class MidiLiveWorkletEngine implements MidiLiveEngine {
    private static readonly STEREO = 2;

    private readonly options: MidiLiveWorkletOptions;
    private playing = false;
    private node: AudioWorkletNode | null = null;
    private waiting: MidiLiveWorkletOrder[] = [];
    /** The last samples, around `nextFrame`, where the next one goes */
    private readonly wave = new Float32Array(MidiLiveSynthesizer.WAVE_FRAMES);
    private nextFrame = 0;
    private sampleRate = MidiLiveSynthesizer.SAMPLE_RATE;

    public constructor(bank: FmInstrumentBank) {
        this.options = { bank: MidiWorkletBanks.toMessage(bank) };
    }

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
            this.node.port.postMessage(order);
        }
    }

    private async start(): Promise<void> {
        try {
            const context = await MidiWorkletContext.acquire();
            // It was stopped while the processor was loaded, and perhaps played again
            if (!this.playing || this.node !== null) {
                return;
            }
            const node = new AudioWorkletNode(context, MIDI_LIVE_WORKLET_PROCESSOR, {
                numberOfInputs: 0,
                outputChannelCount: [MidiLiveWorkletEngine.STEREO],
                processorOptions: this.options,
            });
            node.port.onmessage = (event: MessageEvent) => {
                if (this.node === node) {
                    this.keep(event.data as MidiLiveWorkletWave);
                }
            };
            node.onprocessorerror = () => {
                if (this.node === node) {
                    this.stop();
                }
            };
            node.connect(context.destination);
            this.node = node;
            this.waiting.forEach((order) => node.port.postMessage(order));
            this.waiting = [];
        } catch {
            this.stop();
        }
    }

    private keep(wave: MidiLiveWorkletWave): void {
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
        const order: MidiLiveWorkletOrder = { kind: "stop" };
        this.node?.port.postMessage(order);
        this.node?.disconnect();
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
