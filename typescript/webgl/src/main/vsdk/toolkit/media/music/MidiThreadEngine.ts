import {
    ByteArrayOutputStream,
    FilePersistenceElement,
    type MidiEngine,
    MidiPersistence,
    type MidiSequence,
} from "@vitral/base";
import { MidiWorkletContext } from "./MidiWorkletContext.js";
import type { MidiWorkletMixerOrder, MidiWorkletOrder } from "./MidiWorkletMessages.js";

/**
A `MidiEngine` whose synthesizer plays out of the thread of the page, and sounds in a node of the `AudioContext`. Each
time it starts it has a new node, which ends when it stops.

The position comes from the clock of the sound, and does not depend on how often the page is drawn.
*/
export abstract class MidiThreadEngine implements MidiEngine {
    private static readonly STEREO = 2;

    /** The sequence as a standard MIDI file */
    protected readonly sequence: Uint8Array;
    /** The last change of each control of each channel, for the next processor */
    private readonly mixer = new Map<string, MidiWorkletMixerOrder>();
    private playing = false;
    private context: AudioContext | null = null;
    private node: AudioWorkletNode | null = null;
    /** Counts the orders to play, so that what comes late for an older one is known */
    private plays = 0;
    private second = 0.0;
    /** The time of the context of the first frame of the last order to play, or null before it sounds */
    private startTime: number | null = null;

    public constructor(sequence: MidiSequence) {
        const file = new ByteArrayOutputStream();
        MidiPersistence.exportMidi(sequence, new FilePersistenceElement(file));
        this.sequence = file.toByteArray();
    }

    public play(second: number): boolean {
        this.second = second;
        this.startTime = null;
        this.plays++;
        if (this.playing) {
            this.sendPlay();
            return true;
        }
        this.playing = true;
        void this.start();
        return true;
    }

    private async start(): Promise<void> {
        try {
            const context = await MidiWorkletContext.acquire();
            // It was stopped while the processor was loaded, and perhaps played again
            if (!this.playing || this.node !== null) {
                return;
            }
            this.context = context;
            this.node = this.createNode(context);
            this.mixer.forEach((order) => this.send(order));
            this.sendPlay();
        } catch {
            this.stop();
        }
    }

    /** What plays the music until `end`: it takes the orders of `send`, and `markStart` knows when they are heard. */
    protected abstract createNode(context: AudioContext): AudioWorkletNode;

    protected connectNode(context: AudioContext, processor: string, options: object): AudioWorkletNode {
        const node = new AudioWorkletNode(context, processor, {
            numberOfInputs: 0,
            outputChannelCount: [MidiThreadEngine.STEREO],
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

    /** The first frame of an order to play is heard at a time of the context. */
    protected markStart(play: number, time: number): void {
        if (play === this.plays) {
            this.startTime = time;
        }
    }

    private sendPlay(): void {
        this.send({ kind: "play", second: this.second, play: this.plays });
    }

    protected send(order: MidiWorkletOrder): void {
        this.node?.port.postMessage(order);
    }

    /** The end of what `createNode` made. */
    protected end(_node: AudioWorkletNode): void {
        this.send({ kind: "stop" });
    }

    public stop(): void {
        if (!this.playing) {
            return;
        }
        this.second = this.getPosition();
        this.playing = false;
        this.startTime = null;
        if (this.node !== null) {
            this.end(this.node);
            this.node.disconnect();
        }
        this.node = null;
        this.context = null;
        MidiWorkletContext.release();
    }

    public isPlaying(): boolean {
        return this.playing;
    }

    public getPosition(): number {
        if (this.context === null || this.startTime === null) {
            return this.second;
        }
        return this.second + Math.max(0.0, this.context.currentTime - this.startTime);
    }

    public setVolume(channel: number, volume: number): void {
        this.changeMixer({ kind: "volume", channel, value: volume });
    }

    public setPan(channel: number, pan: number): void {
        this.changeMixer({ kind: "pan", channel, value: pan });
    }

    public setAudible(channel: number, audible: boolean): void {
        this.changeMixer({ kind: "audible", channel, audible });
    }

    private changeMixer(order: MidiWorkletMixerOrder): void {
        this.mixer.set(`${order.kind} ${order.channel}`, order);
        this.send(order);
    }
}
