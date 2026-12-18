// Port of java/base/src/test/vsdk/toolkit/media/sound/SoundMixerTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";
import type { SoundDevice } from "vsdk/toolkit/media/sound/SoundDevice.js";
import { SoundMixer } from "vsdk/toolkit/media/sound/SoundMixer.js";
import type { SoundSource } from "vsdk/toolkit/media/sound/SoundSource.js";

const RATE = 44100;

/** A device that only remembers what it is asked: the tests call fill */
class QuietDevice implements SoundDevice {
    public opens = 0;
    public closes = 0;
    public askedChannels = 0;
    private sampleRate = 0;
    private framesPerPeriod = 0;

    public constructor(
        private readonly present: boolean,
        private readonly channels: number,
    ) {}

    public open(sampleRate: number, channels: number, framesPerPeriod: number): boolean {
        if (!this.present) {
            return false;
        }
        this.opens++;
        this.sampleRate = sampleRate;
        this.askedChannels = channels;
        this.framesPerPeriod = framesPerPeriod;
        return true;
    }

    public close(): void {
        this.closes++;
    }

    public isOpen(): boolean {
        return this.opens > this.closes;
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

/** The same value in every sample */
const constant = (value: number): SoundSource => ({
    fill: (samples: Int16Array, frames: number): void => {
        samples.fill(value, 0, frames * 2);
    },
    isLive: () => false,
});

const soundOf = (channels: number, ...values: number[]): PcmSound =>
    PcmSound.ofSamples(RATE, channels, Int16Array.from(values));

const openMixer = (device: SoundDevice): SoundMixer => {
    const mixer = new SoundMixer(device);
    expect(mixer.open(RATE, 1024)).toBe(true);
    return mixer;
};

/** What the next frames of the device are; it had other samples before */
const expectNext = (mixer: SoundMixer, channels: number, ...expected: number[]): void => {
    const samples = new Int16Array(expected.length).fill(1234);
    mixer.fill(samples, expected.length / channels);
    expect([...samples]).toEqual(expected);
};

/**
The tests of SoundMixer, with a device and the sources that it mixes.
*/
describe("SoundMixerTest", () => {
    // The values that SDL_mixer 2.0.4 gives: the panning multiplies in floating point and truncates
    it("pansAChannelAsSdlMixer", () => {
        const mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(0, soundOf(2, 10000, 10000, 10000, 10000, -10000, -10000));
        mixer.setPanning(0, 100, 200);
        expectNext(mixer, 2, 3921, 7843);
        mixer.setPanning(0, 254, 255);
        expectNext(mixer, 2, 9960, 10000, -9960, -10000);
        expect(mixer.isPlaying(0)).toBe(false);
    });

    it("forgetsThePanningOfAChannelThatStops", () => {
        const tens = soundOf(2, 10000, 10000, 10000, 10000);
        const mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(0, tens);
        mixer.setPanning(0, 0, 0);
        mixer.playChannel(0, tens);
        expectNext(mixer, 2, 10000, 10000);
        mixer.setPanning(0, 0, 0);
        expectNext(mixer, 2, 0, 0, 0, 0);
        mixer.playChannel(0, tens);
        expectNext(mixer, 2, 10000, 10000);
        mixer.haltChannel(0);
        expect(mixer.isPlaying(0)).toBe(false);
        expectNext(mixer, 2, 0, 0);
    });

    it("addsTheChannelsWithSaturation", () => {
        const loud = soundOf(2, 30000, -30000);
        const mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(0, loud);
        mixer.playChannel(1, loud);
        expectNext(mixer, 2, 32767, -32768, 0, 0);
        expect(mixer.isPlaying(0)).toBe(false);
        expect(mixer.isPlaying(1)).toBe(false);
    });

    it("playsAMonoSoundAtBothSides", () => {
        const mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(15, soundOf(1, 100, -200));
        expectNext(mixer, 2, 100, 100, -200, -200, 0, 0);
    });

    it("takesOnlySoundsOf16BitsOfOneOrTwoChannels", () => {
        const mixer = new SoundMixer(new QuietDevice(true, 2));
        const bytes = new PcmSound(RATE, 1, 8, Uint8Array.of(128, 255));

        expect(() => mixer.playChannel(0, bytes)).toThrow(IllegalArgumentException);
        expect(() => mixer.playChannel(0, soundOf(3, 1, 2, 3))).toThrow(IllegalArgumentException);
        mixer.playChannel(0, soundOf(2));
        expect(mixer.isPlaying(0)).toBe(false);
    });

    it("mixesTheMusicTheChannelsAndTheEffectsUntilTheLastClose", () => {
        const device = new QuietDevice(true, 2);
        const loud = constant(32000);
        const mixer = openMixer(device);
        expect(mixer.open(22050, 512)).toBe(true);
        expect(device.opens).toBe(1);
        expect(device.askedChannels).toBe(2);
        expect(device.getFramesPerPeriod()).toBe(1024);
        expect(mixer.getSampleRate()).toBe(RATE);

        mixer.setMusic(constant(5));
        mixer.addEffect(constant(7));
        mixer.playChannel(3, soundOf(2, 10000, 10000, 10000, 10000, 10000, 10000));
        expectNext(mixer, 2, 10012, 10012);
        mixer.addEffect(loud);
        expectNext(mixer, 2, 32767, 32767);
        mixer.removeEffect(loud);
        expectNext(mixer, 2, 10012, 10012, 12, 12);

        mixer.close();
        expect(mixer.isOpen()).toBe(true);
        expect(device.closes).toBe(0);
        mixer.close();
        expect(mixer.isOpen()).toBe(false);
        expect(mixer.getSampleRate()).toBe(0);
        expect(device.closes).toBe(1);
        mixer.close();
        expect(device.closes).toBe(1);
        expectNext(mixer, 2, 0, 0);
    });

    it("fitsTheTwoSidesInTheChannelsOfTheDevice", () => {
        const sides = soundOf(2, 100, 300, 100, 300);
        const mono = openMixer(new QuietDevice(true, 1));
        mono.playChannel(0, sides);
        expectNext(mono, 1, 200, 200, 0);

        const surround = openMixer(new QuietDevice(true, 4));
        surround.playChannel(0, sides);
        expectNext(surround, 4, 100, 300, 0, 0, 100, 300, 0, 0);
    });

    it("isNotOpenWithoutADevice", () => {
        const missing = new SoundMixer(new QuietDevice(false, 2));
        expect(missing.isLive()).toBe(true);
        expect(missing.open(RATE, 1024)).toBe(false);
        expect(missing.isOpen()).toBe(false);
    });

    it("givesThePeriodsAndTheVolumes", () => {
        expect(SoundMixer.framesOfPeriod(44100, 28)).toBe(1024);
        expect(SoundMixer.framesOfPeriod(44100, 70)).toBe(2048);
        expect(SoundMixer.framesOfPeriod(44100, 100)).toBe(4096);
        expect(SoundMixer.framesOfPeriod(1024, 1000)).toBe(1024);
        expect(SoundMixer.framesOfPeriod(8000, 0)).toBe(1);

        const samples = Int16Array.of(100, -101, 32767);
        SoundMixer.scale(samples, 3, SoundMixer.MAX_VOLUME);
        expect([...samples]).toEqual([100, -101, 32767]);
        SoundMixer.scale(samples, 3, 64);
        expect([...samples]).toEqual([50, -50, 16383]);
        SoundMixer.silence(samples, 2);
        expect([...samples]).toEqual([0, 0, 16383]);
    });
});
