// Translation of java/base/src/test/vsdk/toolkit/io/music/GusPatchPersistenceTest.java
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectNe, expectNear, expectTrue } from "../../GTestAssertions.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { GusPatchPersistence } from "vsdk/toolkit/io/music/GusPatchPersistence.js";
import type { SampledInstrument } from "vsdk/toolkit/media/music/synthesis/SampledInstrument.js";
import { SampledInstrumentBank } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.js";
import { SampledInstrumentMap } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.js";

/**
The tests of GusPatchPersistence, with their helpers.
*/
describe("GusPatchPersistenceTest", () => {
    const addNumber = (bytes: number[], value: number, size: number): void => {
        for (let i = 0; i < size; i++) {
            bytes.push((value >> (8 * i)) & 0xff);
        }
    };

    const addText = (bytes: number[], text: string, size: number): void => {
        for (let i = 0; i < size; i++) {
            bytes.push(i < text.length ? text.charCodeAt(i) : 0);
        }
    };

    // A patch of one instrument with one layer, whose sounds come then
    const patchOf = (regions: number): number[] => {
        const bytes: number[] = [];
        addText(bytes, "GF1PATCH110", 12);
        addText(bytes, "ID#000002", 10);
        addText(bytes, "A patch of a test", 60);
        addNumber(bytes, 1, 1);
        addNumber(bytes, 14, 1);
        addNumber(bytes, 0, 1);
        addNumber(bytes, regions, 2);
        addNumber(bytes, 127, 2);
        addNumber(bytes, 0, 4);
        addText(bytes, "", 36);
        addNumber(bytes, 0, 2);
        addText(bytes, "Bell", 16);
        addNumber(bytes, 0, 4);
        addNumber(bytes, 1, 1);
        addText(bytes, "", 40);
        addNumber(bytes, 0, 1);
        addNumber(bytes, 0, 1);
        addNumber(bytes, 0, 4);
        addNumber(bytes, regions, 1);
        addText(bytes, "", 40);
        return bytes;
    };

    const addRegion = (
        bytes: number[],
        dataSize: number,
        loopStart: number,
        loopEnd: number,
        root: number,
        balance: number,
        modes: number,
        scale: number,
    ): void => {
        const rates = [63, 1, 64 + 32, 128 + 1, 192 + 1, 63];
        const offsets = [255, 239, 223, 15, 15, 15];
        const tremolo = [38, 76, 255];
        const vibrato = [19, 190, 64];
        addText(bytes, "sound", 7);
        addNumber(bytes, 0x48, 1);
        addNumber(bytes, dataSize, 4);
        addNumber(bytes, loopStart, 4);
        addNumber(bytes, loopEnd, 4);
        addNumber(bytes, 22050, 2);
        addNumber(bytes, 220000, 4);
        addNumber(bytes, 880000, 4);
        addNumber(bytes, root, 4);
        addNumber(bytes, 512, 2);
        addNumber(bytes, balance, 1);
        bytes.push(...rates, ...offsets, ...tremolo, ...vibrato);
        addNumber(bytes, modes, 1);
        addNumber(bytes, 60, 2);
        addNumber(bytes, scale, 2);
        addText(bytes, "", 36);
    };

    const read = (bytes: number[]): SampledInstrument | null => {
        try {
            return GusPatchPersistence.importPatch(
                FilePersistenceElement.ofBytes(Uint8Array.from(bytes)),
                bytes.length,
            );
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            return null;
        }
    };

    it("ReadsTheSoundsOfAPatch", () => {
        // Arrange: 16 bits with a loop, an envelope and the scale of a piano; and 8 unsigned bits with a fixed pitch
        const bytes = patchOf(2);
        addRegion(bytes, 8, 2, 6, 440000, 7, 1 + 4 + 32 + 64, 1024);
        addNumber(bytes, 0x8000, 2);
        addNumber(bytes, 0x7fff, 2);
        addNumber(bytes, 0x0001, 2);
        addNumber(bytes, 0xffff, 2);
        addRegion(bytes, 3, 0, 0, 880000, 15, 2, 0);
        addNumber(bytes, 0x80, 1);
        addNumber(bytes, 0xff, 1);
        addNumber(bytes, 0x00, 1);

        // Action
        const instrument = read(bytes);

        // Assert
        expectNe(null, instrument);
        expectEq("Bell", instrument!.getName());
        expectEq(2, instrument!.getRegionCount());
        const first = instrument!.getRegion(0);
        expectEq(4, first.getSamples().length);
        expectEq(-32768, first.getSamples()[0]);
        expectEq(32767, first.getSamples()[1]);
        expectEq(-1, first.getSamples()[3]);
        expectEq(22050, first.getSampleRate());
        expectNear(69.0, first.getRootPitch(), 1e-9);
        expectNear(57.0, first.getLowPitch(), 1e-9);
        expectNear(81.0, first.getHighPitch(), 1e-9);
        expectDoubleEq(1.5, first.getLoopStart());
        expectDoubleEq(3.25, first.getLoopEnd());
        expectDoubleEq(0.0, first.getBalance());
        expectDoubleEq(72.0, first.pitchOf(72));
        expectTrue(first.getEnvelope().isHeld());
        expectNear(0.0, first.getEnvelope().getLevel(0), 1e-9);
        expectNear(6.0206, first.getEnvelope().getLevel(1), 1e-9);
        expectNear(90.309, first.getEnvelope().getLevel(3), 1e-9);
        expectNear(1037.145, first.getEnvelope().getSpeed(1), 1e-2);
        expectNear(4.0 * 1037.145, first.getEnvelope().getSpeed(2), 1e-1);
        expectNear(1.0, first.getTremolo().getSweep(), 1e-9);
        expectNear(2.0, first.getTremolo().getFrequency(), 1e-9);
        expectNear(0.25, first.getTremolo().getDepth(), 1e-9);
        expectNear(5.0, first.getVibrato().getFrequency(), 1e-9);

        const last = instrument!.getRegion(1);
        expectEq(3, last.getSamples().length);
        expectEq(0, last.getSamples()[0]);
        expectEq(32512, last.getSamples()[1]);
        expectEq(-32768, last.getSamples()[2]);
        expectFalse(last.hasLoop());
        expectDoubleEq(1.0, last.getBalance());
        expectDoubleEq(60.0, last.pitchOf(72));
    });

    it("TurnsTheSoundsInReverse", () => {
        // Arrange
        const bytes = patchOf(1);
        addRegion(bytes, 4, 0, 1, 440000, 0, 4 + 16, 1024);
        for (let i = 1; i <= 4; i++) {
            addNumber(bytes, i, 1);
        }

        // Action
        const instrument = read(bytes);

        // Assert
        expectNe(null, instrument);
        const region = instrument!.getRegion(0);
        expectEq(4 << 8, region.getSamples()[0]);
        expectEq(1 << 8, region.getSamples()[3]);
        expectDoubleEq(2.75, region.getLoopStart());
        expectDoubleEq(3.5, region.getLoopEnd());
        expectDoubleEq(-1.0, region.getBalance());
    });

    it("RejectsWhatIsNotAPatch", () => {
        // Arrange: another signature, a patch that ends in its header, one without sounds and one cut
        const other = patchOf(1);
        other[0] = "X".charCodeAt(0);
        const start = patchOf(1).slice(0, 100);
        const empty = patchOf(0);
        const missing = patchOf(1);
        addRegion(missing, 100, 0, 0, 440000, 7, 0, 1024);

        // Action and assert
        expectEq(null, read(other));
        expectEq(null, read(start));
        expectEq(null, read(empty));
        expectEq(null, read(missing));
    });

    it("ReadsTheFilesThatAHostGives", async () => {
        // Arrange: a file that comes later, and another one that the host does not have
        const bytes = patchOf(1);
        addRegion(bytes, 1, 0, 0, 440000, 7, 0, 1024);
        addNumber(bytes, 1, 1);
        const open = (fileName: string): Promise<FilePersistenceElement | null> =>
            Promise.resolve(fileName === "bell.pat" ? FilePersistenceElement.ofBytes(Uint8Array.from(bytes)) : null);
        const map = new SampledInstrumentMap();
        map.setProgramFile(3, "bell");
        map.setProgramFile(4, "absent");
        const bank = new SampledInstrumentBank(map);
        const given = new ArrayList<string>();
        given.add("bell");
        const absent = new ArrayList<string>();
        absent.add("absent");

        // Action
        await GusPatchPersistence.importFiles(open, given, bank);
        let problem: unknown = null;
        try {
            await GusPatchPersistence.importFiles(open, absent, bank);
        } catch (e) {
            problem = e;
        }

        // Assert
        expectEq("Bell", bank.getProgram(3)?.getName());
        expectEq(null, bank.getProgram(4));
        expectTrue(problem instanceof IOException);
    });
});
