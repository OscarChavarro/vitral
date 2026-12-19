// Translation of java/base/src/test/vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistenceTest.java
import { describe, it } from "vitest";
import { expectEq, expectNe } from "../../../GTestAssertions.js";
import { DmxGusPatchMapPersistence } from "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.js";
import { IOException } from "java/io/IOException.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import type { SampledInstrumentMap } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.js";

/**
The tests of DmxGusPatchMapPersistence, with their helpers.
*/
describe("DmxGusPatchMapPersistenceTest", () => {
    const read = (text: string, memory: number): SampledInstrumentMap | null => {
        const bytes = Uint8Array.from(text, (c) => c.charCodeAt(0));
        const input = FilePersistenceElement.ofBytes(bytes);
        let map: SampledInstrumentMap | null = null;
        try {
            map = DmxGusPatchMapPersistence.importPatchMap(input, bytes.length, memory);
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            map = null;
        }
        return map;
    };

    it("ReadsTheLinesOfThePatches", () => {
        // Arrange: comments, an empty line, a line with too few fields, spaces and the line ends of DOS
        const text =
            "# The patches\r\n" +
            "\r\n" +
            "0, 2, 1, 0, 0, acpiano # a comment\r\n" +
            "1,2,3\r\n" +
            "2, 2, 1, 2, 2, eguitar\r\n" +
            " 163 , 128, 129, 130, 163 , bdrum1\r\n" +
            "155, 128, 128, 128, 128, highq\r\n" +
            "128, 128, 128, 128, 128, blank";

        // Action
        const small = read(text, 256);
        const large = read(text, 1024);
        const unlimited = read(text, DmxGusPatchMapPersistence.UNLIMITED_MEMORY);

        // Assert: the file of a patch is the one of the first line that has it
        expectNe(null, small);
        expectNe(null, large);
        expectNe(null, unlimited);
        expectEq("eguitar", unlimited!.getProgramFile(2));
        expectEq("bdrum1", unlimited!.getPercussionFile(35));
        expectEq("highq", unlimited!.getPercussionFile(27));
        expectEq("", unlimited!.getPercussionFile(0));
        expectEq("acpiano", small!.getProgramFile(0));
        expectEq("", small!.getProgramFile(1));
        expectEq("acpiano", small!.getProgramFile(2));
        expectEq("eguitar", large!.getProgramFile(2));
        expectEq("bdrum1", large!.getPercussionFile(35));
        expectEq("", large!.getPercussionFile(36));
    });

    it("TheTextEndsAtItsFirstNullCharacter", () => {
        // Arrange: a line, a null character and another line
        const text = "0, 2, 1, 0, 0, acpiano\n\0" + "1, 2, 1, 0, 0, brpiano\n";
        const bytes = Uint8Array.from(text, (c) => c.charCodeAt(0));
        const input = FilePersistenceElement.ofBytes(bytes);

        // Action
        const map = DmxGusPatchMapPersistence.importPatchMap(input, bytes.length, 1024);

        // Assert
        expectEq("acpiano", map.getProgramFile(0));
        expectEq("", map.getProgramFile(1));
    });

    it("ALineWithAWrongNumberIsNotRead", () => {
        // Arrange
        const text = "0, 2, x, 0, 0, acpiano\n";

        // Action
        const map = read(text, 1024);

        // Assert
        expectEq(null, map);
    });
});
