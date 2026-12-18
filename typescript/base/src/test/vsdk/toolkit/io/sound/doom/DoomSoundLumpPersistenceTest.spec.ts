// Port of java/base/src/test/vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistenceTest.java
import { describe, expect, it } from "vitest";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DoomSoundLumpPersistence } from "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.js";
import type { DoomSoundLump } from "vsdk/toolkit/media/doom/DoomSoundLump.js";

const read = (bytes: Uint8Array, name: string): DoomSoundLump | null =>
    DoomSoundLumpPersistence.importSoundLump(FilePersistenceElement.ofBytes(bytes), bytes.length, name);

/**
The sound lumps of Doom of both kinds, as samples with the words of a player.
*/
describe("DoomSoundLumpPersistenceTest", () => {
    it("readsADigitizedSoundWithItsOwnSamples", () => {
        const bytes = new Uint8Array(8 + 100);
        bytes.set([3, 0, 0x11, 0x2b, 100]);

        const lump = read(bytes, "DSPISTOL")!;

        expect(lump.getName()).toBe("DSPISTOL");
        expect(lump.getDescription()).toBe("11025 Hz, 8 bits, mono");
        expect(lump.describe()).toBe("DSPISTOL  11025 Hz, 8 bits, mono");
        expect(lump.getSound().getFrameCount()).toBe(68);
    });

    it("readsASoundOfThePcSpeakerAsSquareWaves", () => {
        const lump = read(Uint8Array.from([0, 0, 2, 0, 1, 1]), "DPPISTOL")!;

        expect(lump.getDescription()).toBe("PC speaker, 2 tones");
        expect(lump.getSound().getSampleRate()).toBe(DoomSoundLumpPersistence.PC_SPEAKER_SAMPLE_RATE);
        expect(lump.getSound().getFrameCount()).toBe(2 * 308);
    });

    it("givesNothingForALumpThatDmxDoesNotPlay", () => {
        expect(read(Uint8Array.from([0, 0, 2, 0, 1, 1]), "DSPISTOL")).toBeNull();
        expect(read(Uint8Array.from([3, 0, 2, 0, 1, 1]), "DPPISTOL")).toBeNull();
    });
});
