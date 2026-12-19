import type { SoundDevice } from "@vitral/base/vsdk/toolkit/media/sound/SoundDevice";
import type { SoundSource } from "@vitral/base/vsdk/toolkit/media/sound/SoundSource";

// What the thread of the sound gives, which the types of the pages do not have
declare const sampleRate: number;

/** The `SoundDevice` inside the thread of the sound: the processor gives it each block of frames to fill. */
export class MidiWorkletSoundDevice implements SoundDevice {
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
