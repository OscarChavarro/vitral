// Port of java/base/src/test/vsdk/toolkit/media/sound/PcmSoundTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Audio } from "vsdk/toolkit/media/sound/Audio.js";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";

/**
The samples of a `PcmSound` in memory, of each number of bits, and its channels.
*/
const soundOf = (rate: number, channels: number, bits: number, ...values: number[]): PcmSound =>
    new PcmSound(rate, channels, bits, Uint8Array.from(values));

describe("PcmSoundTest", () => {
    it("givesTheSamplesFromMinusOneToOneWhateverTheirBits", () => {
        expect([...soundOf(8000, 1, 8, 0, 128, 192).getChannelSamples(0)]).toEqual([-1.0, 0.0, 0.5]);
        expect([...soundOf(8000, 1, 16, 0, 0x80, 0, 0, 0, 0x40).getChannelSamples(0)]).toEqual([-1.0, 0.0, 0.5]);
        expect([...soundOf(8000, 1, 24, 0, 0, 0x80, 0, 0, 0x40).getChannelSamples(0)]).toEqual([-1.0, 0.5]);
        expect([...soundOf(8000, 1, 32, 0, 0, 0, 0x80, 0, 0, 0, 0x40).getChannelSamples(0)]).toEqual([-1.0, 0.5]);
    });

    it("measuresItsFrames", () => {
        const sound = soundOf(4, 2, 16, 1, 2, 3, 4, 5, 6, 7, 8);

        expect(sound.getFrameSize()).toBe(4);
        expect(sound.getFrameCount()).toBe(2);
        expect(sound.getDuration()).toBe(0.5);
        expect(sound.describeFormat()).toBe("4 Hz, 16 bits, stereo");
        expect(soundOf(0, 1, 8, 1, 2).getDuration()).toBe(0);
        expect(Audio.nameOfChannels(1)).toBe("mono");
        expect(Audio.nameOfChannels(6)).toBe("6 channels");
    });

    it("joinsMonoSoundsAsTheTracksOfOneAndGivesThemBack", () => {
        const tracks = new ArrayList<PcmSound>();
        tracks.add(soundOf(8000, 1, 8, 10, 20, 30));
        tracks.add(soundOf(8000, 1, 8, 40));

        const joined = PcmSound.ofChannels(tracks);

        expect(joined.getChannels()).toBe(2);
        expect([...joined.getData()]).toEqual([10, 40, 20, 128, 30, 128]);
        expect([...joined.extractChannel(0).getData()]).toEqual([10, 20, 30]);
        expect([...joined.extractChannel(1).getData()]).toEqual([40, 128, 128]);
    });

    it("doesNotJoinSoundsOfDifferentFormats", () => {
        const tracks = new ArrayList<PcmSound>();
        expect(() => PcmSound.ofChannels(tracks)).toThrow(IllegalArgumentException);
        tracks.add(soundOf(8000, 1, 8, 10));
        tracks.add(soundOf(11025, 1, 8, 10));
        expect(() => PcmSound.ofChannels(tracks)).toThrow(IllegalArgumentException);
    });

    it("isMadeOfItsSamplesOf16Bits", () => {
        const sound = PcmSound.ofSamples(8000, 2, Int16Array.of(1, -2));

        expect(sound.getSampleRate()).toBe(8000);
        expect(sound.getChannels()).toBe(2);
        expect(sound.getBitsPerSample()).toBe(16);
        expect(sound.getFrameCount()).toBe(1);
        expect([...sound.getData()]).toEqual([1, 0, 0xfe, 0xff]);
    });
});
