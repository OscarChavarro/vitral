// Port of java/base/src/test/vsdk/toolkit/media/sound/PcmSoundConverterTest.java
import { describe, expect, it } from "vitest";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";
import { PcmSoundConverter } from "vsdk/toolkit/media/sound/PcmSoundConverter.js";

const soundOf = (rate: number, channels: number, bits: number, ...values: number[]): PcmSound =>
    new PcmSound(rate, channels, bits, Uint8Array.from(values));

const expectConverted = (sound: PcmSound, rate: number, channels: number, ...expected: number[]): void => {
    const converted = PcmSoundConverter.convert(sound, rate, channels);
    expect(converted.getSampleRate()).toBe(rate);
    expect(converted.getChannels()).toBe(channels);
    expect(converted.getBitsPerSample()).toBe(16);
    const samples: number[] = [];
    for (let i = 0; i < converted.getFrameCount() * channels; i++) {
        samples.push(converted.getSample(Math.floor(i / channels), i % channels) * 32768.0);
    }
    expect(samples).toEqual(expected);
};

describe("PcmSoundConverterTest", () => {
    it("interpolatesAMonoSoundInEveryChannel", () => {
        const sound = soundOf(100, 1, 8, 128, 130, 126);
        expectConverted(sound, 200, 2, 0, 0, 256, 256, 512, 512, 0, 0, -512, -512, -512, -512);
        expectConverted(sound, 100, 1, 0, 512, -512);
        expectConverted(sound, 50, 1, 0);
    });

    it("fitsTheChannels", () => {
        const sound = soundOf(100, 2, 8, 130, 134);
        expectConverted(sound, 100, 1, 1024);
        expectConverted(sound, 100, 2, 512, 1536);
        expectConverted(sound, 100, 3, 512, 1536, 0);
    });

    it("isSilentAfterTheEnd", () => {
        const sound = soundOf(100, 1, 8, 255);
        expect(PcmSoundConverter.sampleAt(sound, 0.5, 0, 1)).toBe(127 * 256);
        expect(PcmSoundConverter.sampleAt(sound, 1.0, 0, 1)).toBe(0);
    });

    it("hasNoSamplesWithoutASampleRate", () => {
        expectConverted(soundOf(0, 1, 8, 255, 0), 100, 1);
        expectConverted(soundOf(100, 1, 8, 255, 0), 0, 1);
    });
});
