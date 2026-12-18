// Port of java/base/src/test/vsdk/toolkit/media/sound/StreamedPcmSoundOutputTest.java
import { describe, expect, it } from "vitest";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";
import type { SoundDevice } from "vsdk/toolkit/media/sound/SoundDevice.js";
import type { SoundSource } from "vsdk/toolkit/media/sound/SoundSource.js";
import { StreamedPcmSoundOutput } from "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.js";

/**
A device without a thread, which the test asks for samples, of a fixed format, 0 to take the one asked for
*/
class FakeSoundDevice implements SoundDevice {
    private sampleRate = 0;
    private channels = 0;
    private framesPerPeriod = 0;
    private source: SoundSource | null = null;

    public constructor(
        private readonly fixedRate: number,
        private readonly fixedChannels: number,
    ) {}

    public ask(frames: number): number[] {
        const samples = new Int16Array(frames * this.channels);
        this.source!.fill(samples, frames);
        return [...samples];
    }

    public open(inSampleRate: number, inChannels: number, inFramesPerPeriod: number, inSource: SoundSource): boolean {
        this.sampleRate = this.fixedRate > 0 ? this.fixedRate : inSampleRate;
        this.channels = this.fixedChannels > 0 ? this.fixedChannels : inChannels;
        this.framesPerPeriod = inFramesPerPeriod;
        this.source = inSource;
        return true;
    }

    public close(): void {
        this.source = null;
    }

    public isOpen(): boolean {
        return this.source !== null;
    }

    public getSampleRate(): number {
        return this.sampleRate;
    }

    public getChannels(): number {
        return this.channels;
    }

    public getFramesPerPeriod(): number {
        return this.framesPerPeriod;
    }
}

const soundOf = (rate: number, channels: number, ...values: number[]): PcmSound =>
    new PcmSound(rate, channels, 8, Uint8Array.from(values));

/**
The samples that `StreamedPcmSoundOutput` gives to a device of each format, and its clock.
*/
describe("StreamedPcmSoundOutputTest", () => {
    it("givesTheSamplesOfTheSoundAndThenSilence", () => {
        const device = new FakeSoundDevice(0, 0);
        const output = new StreamedPcmSoundOutput(soundOf(100, 1, 0, 128, 255), device);

        expect(output.start(0.0)).toBe(true);

        expect(device.getSampleRate()).toBe(100);
        expect(device.getFramesPerPeriod()).toBe(100 / StreamedPcmSoundOutput.PERIODS_PER_SECOND);
        expect(device.ask(5)).toEqual([-32768, 0, 127 * 256, 0, 0]);
    });

    it("keepsTheSamplesOf16Bits", () => {
        const device = new FakeSoundDevice(0, 0);
        const data = Uint8Array.from([0x34, 0x12, 0xff, 0x7f, 0xff, 0xff]);
        const output = new StreamedPcmSoundOutput(new PcmSound(100, 1, 16, data), device);

        output.start(0.0);

        expect(device.ask(3)).toEqual([0x1234, 0x7fff, -1]);
    });

    it("startsFromAPosition", () => {
        const device = new FakeSoundDevice(0, 0);
        const output = new StreamedPcmSoundOutput(soundOf(100, 1, 0, 128, 255), device);

        output.start(0.01);

        expect(device.ask(2)).toEqual([0, 127 * 256]);
    });

    it("interpolatesWhenTheDeviceHasAnotherSampleRate", () => {
        const device = new FakeSoundDevice(200, 0);
        const output = new StreamedPcmSoundOutput(soundOf(100, 1, 128, 192, 128), device);

        output.start(0.0);

        expect(device.ask(6)).toEqual([0, 8192, 16384, 8192, 0, 0]);
    });

    it("placesTheChannelsOfTheSoundInTheOnesOfTheDevice", () => {
        const stereo = new FakeSoundDevice(0, 2);
        const mono = new FakeSoundDevice(0, 1);
        const wide = new FakeSoundDevice(0, 3);
        const twoChannels = soundOf(100, 2, 192, 128);

        new StreamedPcmSoundOutput(soundOf(100, 1, 192), stereo).start(0.0);
        new StreamedPcmSoundOutput(twoChannels, mono).start(0.0);
        new StreamedPcmSoundOutput(twoChannels, wide).start(0.0);

        expect(stereo.ask(1)).toEqual([16384, 16384]);
        expect(mono.ask(1)).toEqual([8192]);
        expect(wide.ask(1)).toEqual([16384, 0, 0]);
    });

    it("countsWhatIsHeardAndEndsAfterTheSilenceThatLetsTheBuffersPlay", () => {
        const device = new FakeSoundDevice(0, 0);
        const output = new StreamedPcmSoundOutput(new PcmSound(100, 1, 8, new Uint8Array(10)), device);

        expect(output.isPlaying()).toBe(false);
        output.start(0.02);
        device.ask(4);
        expect(output.getPosition()).toBe(0.02);
        device.ask(5);
        expect(output.getPosition()).toBe(0.07);
        device.ask(12);
        expect(output.isPlaying()).toBe(true);
        device.ask(2);
        expect(output.isPlaying()).toBe(false);
        output.stop();
        expect(device.isOpen()).toBe(false);
    });
});
