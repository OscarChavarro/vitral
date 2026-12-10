// Translation of cpp/base/src/test/vsdk/toolkit/io/sound/DmxSoundPersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DmxSoundPersistence } from "@vitral/base/vsdk/toolkit/io/sound/DmxSoundPersistence";
import type { PcmSound } from "@vitral/base/vsdk/toolkit/media/sound/PcmSound";
import { expectEq, expectNe } from "../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../geometry/doom/wad/DoomTestWads.js";

/**
The tests of DmxSoundPersistence, with their helpers. They live in
`@vitral/fs` because one of them reads the WAD files of the tests.
*/
describe("DmxSoundPersistenceTest", () => {
    /**
    A DMX lump of a format, a rate and a number of samples (the sample i is i), with extra bytes after them
    */
    const lumpOf = (
        format: number,
        rate: number,
        samples: number,
        declared: number,
        extra: number,
    ): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        bytes.add(format & 0xff);
        bytes.add(0);
        bytes.add(rate & 0xff);
        bytes.add((rate >> 8) & 0xff);
        for (let i = 0; i < 4; i++) {
            bytes.add((declared >> (8 * i)) & 0xff);
        }
        for (let i = 0; i < samples + extra; i++) {
            bytes.add(i & 0xff);
        }
        return bytes;
    };

    const read = (bytes: ArrayList<number>): PcmSound | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        const sound = DmxSoundPersistence.importSound(input, bytes.size());
        return sound;
    };

    it("ReadsTheSamplesBetweenThePaddings", () => {
        // Arrange
        const bytes = lumpOf(3, 11025, 100, 100, 4);

        // Action
        const sound = read(bytes);

        // Assert: the 16 samples at each end are not played, nor the bytes after the samples
        expectNe(null, sound);
        expectEq(11025, sound!.getSampleRate());
        expectEq(1, sound!.getChannels());
        expectEq(8, sound!.getBitsPerSample());
        expectEq(68, sound!.getFrameCount());
        expectEq(16, sound!.getData().get(0));
        expectEq(83, sound!.getData().get(67));
    });

    it("DoesNotReadWhatDmxDoesNotPlay", () => {
        // Arrange: another format, more samples than the lump has, too few samples, and the shortest sound played
        const speaker = lumpOf(0, 140, 100, 100, 0);
        const cut = lumpOf(3, 11025, 100, 101, 0);
        const shortest = lumpOf(3, 11025, 48, 48, 0);
        const played = lumpOf(3, 11025, 49, 49, 0);

        // Action
        const fromSpeaker = read(speaker);
        const fromCut = read(cut);
        const fromShortest = read(shortest);
        const fromPlayed = read(played);

        // Assert
        expectEq(null, fromSpeaker);
        expectEq(null, fromCut);
        expectEq(null, fromShortest);
        expectNe(null, fromPlayed);
        expectEq(17, fromPlayed!.getFrameCount());
    });

    it("ReadsTheSoundOfThePistolOfDoom", (context: TestContext) => {
        // Arrange
        const path = DoomTestWads.pathOf("doom.wad");
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const pistol = directory.getLump(directory.findLump("DSPISTOL"));
        input.seek(pistol.getPosition());

        // Action
        const sound = DmxSoundPersistence.importSound(input, pistol.getSize());
        input.close();

        // Assert: the header, then the samples but the paddings
        expectNe(null, sound);
        expectEq(11025, sound!.getSampleRate());
        expectEq(
            pistol.getSize() - DmxSoundPersistence.HEADER_SIZE - 2 * DmxSoundPersistence.PADDING,
            sound!.getFrameCount(),
        );
    });
});
