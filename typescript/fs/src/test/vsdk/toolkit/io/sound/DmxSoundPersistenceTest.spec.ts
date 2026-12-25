// Translation of cpp/base/src/test/vsdk/toolkit/io/sound/DmxSoundPersistenceTest.cpp
import { describe, expect, it, type TestContext } from "vitest";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { MonitoredPersistenceElement } from "@vitral/base/vsdk/toolkit/io/MonitoredPersistenceElement";
import { PersistenceOperation } from "@vitral/base/vsdk/toolkit/io/PersistenceOperation";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DmxSoundPersistence } from "@vitral/base/vsdk/toolkit/io/sound/DmxSoundPersistence";
import { WavPersistence } from "@vitral/base/vsdk/toolkit/io/sound/WavPersistence";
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

    /**
    The position after reading the lump, followed by bytes of another lump
    */
    const positionAfter = (bytes: ArrayList<number>): number => {
        const file = new ArrayList<number>(bytes);
        for (let i = 0; i < 8; i++) {
            file.add(0xee);
        }
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(file));
        DmxSoundPersistence.importSound(input, bytes.size());
        return input.position();
    };

    /**
    The labels started while reading the lump, indented by their depth, with their types and offsets
    */
    const labelsOf = (bytes: ArrayList<number>): string[] => {
        const labels: string[] = [];
        const depths = new Map<number, number>();
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(Uint8Array.from(bytes)), (e) => {
            if (e.getOperation() === PersistenceOperation.LABEL_START) {
                const depth = e.getParentLabelId() < 0 ? 0 : depths.get(e.getParentLabelId())! + 1;
                depths.set(e.getLabelId(), depth);
                labels.push(
                    "  ".repeat(depth) +
                        String(e.getLabelName()) +
                        ":" +
                        String(e.getLabelType()) +
                        "@" +
                        String(e.getOffset()),
                );
            }
        });
        DmxSoundPersistence.importSound(input, bytes.size());
        return labels;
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
        expectEq(16, sound!.getData()[0]!);
        expectEq(83, sound!.getData()[67]!);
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

    it("DoesNotReadALumpShorterThanTheHeader", () => {
        // Arrange: the format and the rate, without the number of samples
        const bytes = new ArrayList<number>(lumpOf(3, 11025, 0, 0, 0).toArray().slice(0, 4));

        // Action
        const sound = read(bytes);

        // Assert
        expectEq(null, sound);
    });

    it("ReadsEveryByteOfTheLumpAndNoneAfterIt", () => {
        // Arrange: a sound with extra bytes, one cut, one of another format, and a lump shorter than the header
        const extra = lumpOf(3, 11025, 100, 100, 5);
        const cut = lumpOf(3, 11025, 100, 101, 0);
        const speaker = lumpOf(0, 140, 10, 10, 0);
        const tiny = new ArrayList<number>(speaker.toArray().slice(0, 5));

        // Action
        const afterExtra = positionAfter(extra);
        const afterCut = positionAfter(cut);
        const afterSpeaker = positionAfter(speaker);
        const afterTiny = positionAfter(tiny);

        // Assert
        expectEq(extra.size(), afterExtra);
        expectEq(cut.size(), afterCut);
        expectEq(speaker.size(), afterSpeaker);
        expectEq(tiny.size(), afterTiny);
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

    it("LabelsEachFieldOfTheSound", () => {
        // Arrange
        const bytes = lumpOf(3, 11025, 100, 100, 4);

        // Action
        const labels = labelsOf(bytes);

        // Assert: the header is read field by field, then the samples in three runs
        expect(labels).toEqual([
            "sound:vsdk.toolkit.media.sound.PcmSound@0",
            "  leadingPadding:byte[]@8",
            "  samples:byte[]@24",
            "  trailingPadding:byte[]@92",
        ]);
    });

    it("WritesTheSoundOfThePistolOfDoomAsAWave", (context: TestContext) => {
        // Arrange
        const path = DoomTestWads.pathOf("doom.wad");
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const pistol = directory.getLump(directory.findLump("DSPISTOL"));
        input.seek(pistol.getPosition());
        const sound = DmxSoundPersistence.importSound(input, pistol.getSize())!;
        input.close();
        const bytes = new ByteArrayOutputStream();

        // Action
        WavPersistence.exportWav(new FilePersistenceElement(bytes), sound);
        const wave = WavPersistence.importWav(FilePersistenceElement.ofBytes(bytes.toByteArray()), bytes.size());

        // Assert: a header of 44 bytes, the samples and the padding of an odd number of them
        expectEq(44 + sound.getFrameCount() + (sound.getFrameCount() % 2), bytes.size());
        expectNe(null, wave);
        expectEq(11025, wave!.getSampleRate());
        expect(wave!.getData()).toEqual(sound.getData());
    });
});
