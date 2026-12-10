// Translation of cpp/base/src/test/vsdk/toolkit/io/music/DmxGusPatchTablePersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectNe, expectTrue } from "../../GTestAssertions.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DmxGusPatchTablePersistence } from "vsdk/toolkit/io/music/DmxGusPatchTablePersistence.js";
import type { DmxGusPatchTable } from "vsdk/toolkit/media/music/DmxGusPatchTable.js";

/**
The tests of DmxGusPatchTablePersistence, with their helpers. The C++ text
ends at its null character; the TypeScript strings carry no terminator.
*/
describe("DmxGusPatchTablePersistenceTest", () => {
    const read = (text: string): DmxGusPatchTable | null => {
        const bytes = new ArrayList<number>();
        for (let i = 0; i < text.length && text.charCodeAt(i) !== 0; i++) {
            bytes.add(text.charCodeAt(i) & 0xff);
        }
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        let table: DmxGusPatchTable | null = null;
        try {
            table = DmxGusPatchTablePersistence.importPatchTable(input, bytes.size());
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            table = null;
        }
        return table;
    };

    it("ReadsTheLinesOfThePatches", () => {
        // Arrange: comments, an empty line, a line with too few fields, spaces and the line ends of DOS
        const text =
            "# The patches\r\n" +
            "\r\n" +
            "0, 2, 1, 0, 0, acpiano # a comment\r\n" +
            "1,2,3\r\n" +
            " 163 , 128, 129, 130, 163 , bdrum1";

        // Action
        const table = read(text);

        // Assert
        expectNe(null, table);
        expectEq(2, table!.getCount());
        expectEq(0, table!.getPatch(0).getInstrument());
        expectEq(2, table!.getPatch(0).getPatch(0));
        expectEq(1, table!.getPatch(0).getPatch(1));
        expectTrue(table!.getPatch(0).getName() === "acpiano");
        expectEq(163, table!.getPatch(1).getPatch(3));
        expectTrue(table!.getPatch(1).getName() === "bdrum1");
        expectEq(1, table!.find(163));
        expectEq(-1, table!.find(5));
    });

    it("TheTextEndsAtItsFirstNullCharacter", () => {
        // Arrange: a line, a null character and another line
        const text = "0, 2, 1, 0, 0, acpiano\n\0" + "1, 2, 1, 0, 0, brpiano\n";
        const bytes = new ArrayList<number>();
        for (let i = 0; i < text.length; i++) {
            bytes.add(text.charCodeAt(i) & 0xff);
        }
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));

        // Action
        const table = DmxGusPatchTablePersistence.importPatchTable(input, bytes.size());

        // Assert
        expectEq(1, table.getCount());
        expectTrue(table.getPatch(0).getName() === "acpiano");
    });

    it("ALineWithAWrongNumberIsNotRead", () => {
        // Arrange
        const text = "0, 2, x, 0, 0, acpiano\n";

        // Action
        const table = read(text);

        // Assert
        expectEq(null, table);
    });
});
