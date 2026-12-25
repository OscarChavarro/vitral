// Translation of cpp/base/src/test/vsdk/toolkit/io/sound/DmxPcSpeakerPersistenceTest.cpp
import { describe, expect, it } from "vitest";
import { expectEq, expectNe } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MonitoredPersistenceElement } from "vsdk/toolkit/io/MonitoredPersistenceElement.js";
import { PersistenceOperation } from "vsdk/toolkit/io/PersistenceOperation.js";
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

    /**
    The position after reading the lump, followed by bytes of another lump
    */
    const positionAfter = (bytes: ArrayList<number>): number => {
        const file = new ArrayList<number>(bytes);
        for (let i = 0; i < 8; i++) {
            file.add(0xee);
        }
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(file));
        DmxPcSpeakerPersistence.importSound(input, bytes.size());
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
        DmxPcSpeakerPersistence.importSound(input, bytes.size());
        return labels;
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

    it("DoesNotReadALumpShorterThanTheHeader", () => {
        // Arrange: the format, without the number of tones
        const bytes = new ArrayList<number>(lumpOf(0, 0, 0).toArray().slice(0, 2));

        // Action
        const sound = read(bytes);

        // Assert
        expectEq(null, sound);
    });

    it("ReadsEveryByteOfTheLumpAndNoneAfterIt", () => {
        // Arrange: a sound with extra bytes, one cut, one of another format, and a lump shorter than the header
        const extra = lumpOf(0, 3, 5);
        const cut = lumpOf(0, 6, 5);
        const digitized = lumpOf(3, 3, 5);
        const tiny = new ArrayList<number>(extra.toArray().slice(0, 3));

        // Action
        const afterExtra = positionAfter(extra);
        const afterCut = positionAfter(cut);
        const afterDigitized = positionAfter(digitized);
        const afterTiny = positionAfter(tiny);

        // Assert
        expectEq(extra.size(), afterExtra);
        expectEq(cut.size(), afterCut);
        expectEq(digitized.size(), afterDigitized);
        expectEq(tiny.size(), afterTiny);
    });

    it("LabelsEachFieldOfTheSound", () => {
        // Arrange
        const bytes = lumpOf(0, 3, 5);

        // Action
        const labels = labelsOf(bytes);

        // Assert: the header is read field by field, then the tones in one run
        expect(labels).toEqual(["sound:vsdk.toolkit.media.sound.PcSpeakerSound@0", "  tones:byte[]@4"]);
    });
});
