// Translation of java/base/src/test/vsdk/toolkit/io/geometry/doom/DoomWadPersistenceTest.java
import { describe, it } from "vitest";
import { expectEq } from "../../../GTestAssertions.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MonitoredPersistenceElement } from "vsdk/toolkit/io/MonitoredPersistenceElement.js";
import { PersistenceOperation } from "vsdk/toolkit/io/PersistenceOperation.js";
import { DoomWadPersistence } from "vsdk/toolkit/io/geometry/doom/DoomWadPersistence.js";

/**
The tests of DoomWadPersistence, with their helpers.
*/
describe("DoomWadPersistenceTest", () => {
    const HEADER_SIZE = 12;
    const LUMP_SIZE = 4;

    const addInt = (bytes: number[], value: number): void => {
        for (let i = 0; i < 4; i++) {
            bytes.push((value >> (8 * i)) & 0xff);
        }
    };

    const addText = (bytes: number[], text: string, size: number): void => {
        for (let i = 0; i < size; i++) {
            bytes.push(i < text.length ? text.charCodeAt(i) : 0);
        }
    };

    /**
    A WAD whose lumps are one integer 0: a table that counts no elements
    */
    const wadOf = (names: string[]): Uint8Array => {
        const bytes: number[] = [];
        addText(bytes, "PWAD", 4);
        addInt(bytes, names.length);
        addInt(bytes, HEADER_SIZE + LUMP_SIZE * names.length);
        for (let i = 0; i < names.length; i++) {
            addInt(bytes, 0);
        }
        names.forEach((name, i) => {
            addInt(bytes, HEADER_SIZE + LUMP_SIZE * i);
            addInt(bytes, LUMP_SIZE);
            addText(bytes, name, 8);
        });
        return Uint8Array.from(bytes);
    };

    /**
    The folders and the lumps of contents, in the order in which they are read, each one after the > of its depth
    */
    const contentsOf = (wad: Uint8Array): string => {
        let contents = "";
        const depths = new Map<number, number>();
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(wad), (e) => {
            if (e.getOperation() !== PersistenceOperation.LABEL_START) {
                return;
            }
            const parent = depths.get(e.getParentLabelId());
            if (e.getLabelName() === "contents") {
                depths.set(e.getLabelId(), 0);
            } else if (parent !== undefined && parent < 2) {
                depths.set(e.getLabelId(), parent + 1);
                contents += `${">".repeat(parent + 1)}${String(e.getLabelName())}:${String(e.getLabelType())} `;
            }
        });
        DoomWadPersistence.importWad(input);
        return contents;
    };

    it("PutsTheTablesOfThePatchesInAFolderAndReadsTheirNamesFirst", () => {
        // Arrange
        const names = ["TEXTURE1", "TEXTURE2", "PNAMES"];

        // Action
        const contents = contentsOf(wadOf(names));

        // Assert
        expectEq(
            ">Patches:patchTables >>PNAMES:vsdk.toolkit.media.doom.DoomPatchNames " +
                ">>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] " +
                ">>TEXTURE2:vsdk.toolkit.media.doom.DoomTextureDefinition[] ",
            contents,
        );
    });
});
