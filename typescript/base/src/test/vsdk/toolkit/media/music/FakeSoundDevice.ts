// Translation of java/base/src/test/vsdk/toolkit/media/music/FakeSoundDevice.java
import type { SoundDevice } from "vsdk/toolkit/media/sound/SoundDevice.js";
import type { SoundSource } from "vsdk/toolkit/media/sound/SoundSource.js";

/**
A device that asks for its samples only when the test says so
*/
export class FakeSoundDevice implements SoundDevice {
    private readonly working: boolean;
    private source: SoundSource | null;
    private framesPerPeriod: number;

    public constructor(inWorking: boolean) {
        this.working = inWorking;
        this.source = null;
        this.framesPerPeriod = 0;
    }

    public open(sampleRate: number, channels: number, inFramesPerPeriod: number, inSource: SoundSource): boolean {
        if (!this.working) {
            return false;
        }
        this.source = inSource;
        this.framesPerPeriod = inFramesPerPeriod;
        return true;
    }

    public close(): void {
        this.source = null;
    }

    public isOpen(): boolean {
        return this.source !== null;
    }

    public getSampleRate(): number {
        return 44100;
    }

    public getChannels(): number {
        return 2;
    }

    public getFramesPerPeriod(): number {
        return this.framesPerPeriod;
    }

    /**
    Asks for some periods, and gives the samples of the last one
    */
    public play(periods: number): Int16Array {
        const samples = new Int16Array(2 * this.framesPerPeriod);
        for (let i = 0; i < periods; i++) {
            this.source!.fill(samples, this.framesPerPeriod);
        }
        return samples;
    }
}
