import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { MidiPersistence } from "@vitral/base/vsdk/toolkit/io/music/MidiPersistence";
import { MidiSequencer } from "@vitral/base/vsdk/toolkit/media/music/MidiSequencer";
import { FmSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/synthesis/FmSynthesizer";
import type { SoundDevice } from "@vitral/base/vsdk/toolkit/media/sound/SoundDevice";
import type { SoundSource } from "@vitral/base/vsdk/toolkit/media/sound/SoundSource";
import {
    MIDI_WORKLET_PROCESSOR,
    MidiWorkletBanks,
    type MidiWorkletOptions,
    type MidiWorkletOrder,
    type MidiWorkletStart,
} from "./MidiWorkletMessages.js";

// What the thread of the sound gives, which the types of the pages do not have
declare const currentTime: number;
declare const sampleRate: number;
declare function registerProcessor(name: string, processor: unknown): void;
declare class AudioWorkletProcessor {
    readonly port: MessagePort;
}

/** The `SoundDevice` inside the thread of the sound: the processor gives it each block of frames to fill. */
class MidiWorkletSoundDevice implements SoundDevice {
    private static readonly BLOCK = 128;
    private static readonly STEREO = 2;
    private source: SoundSource | null = null;
    private samples = new Int16Array(MidiWorkletSoundDevice.STEREO * MidiWorkletSoundDevice.BLOCK);

    public open(_sampleRate: number, _channels: number, _framesPerPeriod: number, source: SoundSource): boolean {
        this.source = source;
        return true;
    }

    public close(): void {
        this.source = null;
    }

    public isOpen(): boolean {
        return this.source !== null;
    }

    public getSampleRate(): number {
        return sampleRate;
    }

    public getChannels(): number {
        return MidiWorkletSoundDevice.STEREO;
    }

    public getFramesPerPeriod(): number {
        return MidiWorkletSoundDevice.BLOCK;
    }

    public fill(left: Float32Array, right: Float32Array): void {
        if (this.source === null) {
            return;
        }
        if (this.samples.length !== MidiWorkletSoundDevice.STEREO * left.length) {
            this.samples = new Int16Array(MidiWorkletSoundDevice.STEREO * left.length);
        }
        this.source.fill(this.samples, left.length);
        for (let i = 0; i < left.length; i++) {
            left[i] = this.samples[2 * i]! / 32768.0;
            right[i] = this.samples[2 * i + 1]! / 32768.0;
        }
    }
}

/**
Plays a MIDI sequence with the `FmSynthesizer` in the thread of the sound of the Web Audio API, where the frames that
the page takes long to draw are not heard. `MidiWorkletEngine` is its side in the page.

This file is not imported by the page: `scripts/bundleWorklet.mjs` puts it, with all it needs, in `MidiWorkletCode`.
*/
class MidiWorkletProcessor extends AudioWorkletProcessor {
    private readonly device = new MidiWorkletSoundDevice();
    private readonly sequencer: MidiSequencer;
    /** The play order whose first frame was not given yet, or null */
    private pendingPlay: number | null = null;
    private ended = false;

    public constructor(options: { readonly processorOptions: MidiWorkletOptions }) {
        super();
        const { sequence, bank } = options.processorOptions;
        this.sequencer = new MidiSequencer(
            MidiPersistence.importMidi(FilePersistenceElement.ofBytes(sequence), sequence.length),
            new FmSynthesizer(MidiWorkletBanks.ofMessage(bank)),
            this.device,
        );
        this.port.onmessage = (event: MessageEvent) => this.take(event.data as MidiWorkletOrder);
    }

    private take(order: MidiWorkletOrder): void {
        switch (order.kind) {
            case "play":
                this.sequencer.play(order.second);
                this.pendingPlay = order.play;
                break;
            case "volume":
                this.sequencer.setVolume(order.channel, order.value);
                break;
            case "pan":
                this.sequencer.setPan(order.channel, order.value);
                break;
            case "audible":
                this.sequencer.setAudible(order.channel, order.audible);
                break;
            case "stop":
                this.sequencer.stop();
                this.ended = true;
                break;
        }
    }

    /** Called by the browser for each block of frames, until it gives false. */
    public process(_inputs: Float32Array[][], outputs: Float32Array[][]): boolean {
        const left = outputs[0]?.[0];
        const right = outputs[0]?.[1];
        if (left === undefined || right === undefined) {
            return !this.ended;
        }
        if (this.pendingPlay !== null) {
            const start: MidiWorkletStart = { play: this.pendingPlay, time: currentTime };
            this.port.postMessage(start);
            this.pendingPlay = null;
        }
        this.device.fill(left, right);
        return !this.ended;
    }
}

registerProcessor(MIDI_WORKLET_PROCESSOR, MidiWorkletProcessor);
