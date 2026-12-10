// Translation of cpp/base/src/test/vsdk/toolkit/io/sound/DmxPcSpeakerPersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectNe } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DmxPcSpeakerPersistence } from "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.js";
import type { PcSpeakerSound } from "vsdk/toolkit/media/sound/PcSpeakerSound.js";

/**
The tests of DmxPcSpeakerPersistence, with their helpers.
*/
describe("DmxPcSpeakerPersistenceTest", () => {
    /**
    A PC speaker lump of a format and a declared number of tones, with tones tones (the tone i is i + 1)
    */
    const lumpOf = (format: number, declared: number, tones: number): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        bytes.add(format & 0xff);
        bytes.add(0);
        bytes.add(declared & 0xff);
        bytes.add((declared >> 8) & 0xff);
        for (let i = 0; i < tones; i++) {
            bytes.add((i + 1) & 0xff);
        }
        return bytes;
    };

    const read = (bytes: ArrayList<number>): PcSpeakerSound | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        const sound = DmxPcSpeakerPersistence.importSound(input, bytes.size());
        return sound;
    };

    it("ReadsTheDeclaredTones", () => {
        // Arrange: 3 tones declared, 5 in the lump
        const bytes = lumpOf(0, 3, 5);

        // Action
        const sound = read(bytes);

        // Assert
        expectNe(null, sound);
        expectEq(3, sound!.getLength());
        expectEq(1, sound!.getTone(0));
        expectEq(3, sound!.getTone(2));
    });

    it("DoesNotReadWhatDmxDoesNotPlay", () => {
        // Arrange: a digitized sound, and more tones declared than the lump has
        const digitized = lumpOf(3, 3, 5);
        const cut = lumpOf(0, 6, 5);

        // Action
        const fromDigitized = read(digitized);
        const fromCut = read(cut);

        // Assert
        expectEq(null, fromDigitized);
        expectEq(null, fromCut);
    });
});
