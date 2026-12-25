// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { MonitoredPersistenceElement } from "@vitral/base/vsdk/toolkit/io/MonitoredPersistenceElement";
import { PersistenceOperation } from "@vitral/base/vsdk/toolkit/io/PersistenceOperation";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomTextureDefinitionPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence";
import { DoomPatchNames } from "@vitral/base/vsdk/toolkit/media/doom/DoomPatchNames";
import { DoomPatchPlacement } from "@vitral/base/vsdk/toolkit/media/doom/DoomPatchPlacement";
import { DoomTextureDefinition } from "@vitral/base/vsdk/toolkit/media/doom/DoomTextureDefinition";
import { expectEq } from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomTextureDefinitionPersistence, with their helpers. They live
in `@vitral/fs` because one of them reads the WAD files of the tests.
*/
describe("DoomTextureDefinitionPersistenceTest", () => {
    const addShort = (bytes: ArrayList<number>, value: number): void => {
        bytes.add(value & 0xff);
        bytes.add((value >> 8) & 0xff);
    };

    const addInt = (bytes: ArrayList<number>, value: number): void => {
        addShort(bytes, value & 0xffff);
        addShort(bytes, (value >> 16) & 0xffff);
    };

    const addName = (bytes: ArrayList<number>, name: string): void => {
        for (let i = 0; i < 8; i++) {
            bytes.add(i < name.length ? name.charCodeAt(i) & 0xff : 0);
        }
    };

    /**
    A TEXTURE1 of Doom with the texture WALL of 16 x 8 and a patch at (-2, 1),
    the patch of the index of PNAMES
    */
    const oneTexture = (patch: number): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        addInt(bytes, 1);
        addInt(bytes, 8);
        addName(bytes, "WALL");
        addInt(bytes, 0);
        addShort(bytes, 16);
        addShort(bytes, 8);
        addInt(bytes, 0);
        addShort(bytes, 1);
        addShort(bytes, -2);
        addShort(bytes, 1);
        addShort(bytes, patch);
        addShort(bytes, 1);
        addShort(bytes, 0);
        return bytes;
    };

    /**
    A TEXTURE1 of Strife with a texture of one patch and another of two: its records have no unused fields
    */
    const texturesOfStrife = (): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        addInt(bytes, 2);
        addInt(bytes, 12);
        addInt(bytes, 36);
        for (let i = 1; i <= 2; i++) {
            addName(bytes, "BRKGRY0" + i);
            addInt(bytes, 0);
            addShort(bytes, 64);
            addShort(bytes, 128);
            addShort(bytes, i);
            for (let p = 0; p < i; p++) {
                addShort(bytes, 8 * p);
                addShort(bytes, 0);
                addShort(bytes, p);
            }
        }
        return bytes;
    };

    const importDefinitions = (
        bytes: ArrayList<number>,
        patchNames: DoomPatchNames,
    ): ArrayList<DoomTextureDefinition> => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        return DoomTextureDefinitionPersistence.importTextureDefinitions(input, bytes.size(), patchNames);
    };

    /**
    The definition of the name in TEXTURE1 of a WAD file of the tests; its name is empty when the file is not there
    */
    const findDefinition = (fileName: string, name: string): DoomTextureDefinition => {
        const path = DoomTestWads.pathOf(fileName);
        const input = DoomTestWads.open(path);
        if (input === null) {
            return new DoomTextureDefinition();
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const pnames = directory.getLump(directory.findLump("PNAMES"));
        input.seek(pnames.getPosition());
        const names = DoomTextureDefinitionPersistence.importPatchNames(input, pnames.getSize());
        const texture1 = directory.getLump(directory.findLump("TEXTURE1"));
        input.seek(texture1.getPosition());
        const definitions = DoomTextureDefinitionPersistence.importTextureDefinitions(input, texture1.getSize(), names);
        input.close();
        for (let i = 0; i < definitions.size(); i++) {
            if (definitions.get(i).getName() === name) {
                return definitions.get(i);
            }
        }
        return new DoomTextureDefinition("not found", 0, 0, new ArrayList<DoomPatchPlacement>());
    };

    it("ReadsTheNamesOfThePatches", () => {
        // Arrange
        const bytes = new ArrayList<number>();
        addInt(bytes, 2);
        addName(bytes, "WALL00_1");
        addName(bytes, "DOOR2");
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));

        // Action
        const names = DoomTextureDefinitionPersistence.importPatchNames(input, bytes.size());

        // Assert
        expectEq(2, names.getCount());
        expectEq("WALL00_1", names.getName(0));
        expectEq("DOOR2", names.getName(1));
    });

    it("LabelsTheCountAndTheNamesOfThePatches", () => {
        // Arrange
        const bytes = new ArrayList<number>();
        addInt(bytes, 2);
        addName(bytes, "WALL00_1");
        addName(bytes, "DOOR2");
        let read = "";
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(Uint8Array.from(bytes)), (e) => {
            if (e.getOperation() === PersistenceOperation.LABEL_START) {
                read += `${String(e.getLabelName())}:${String(e.getLabelType())}@${String(e.getOffset())} `;
            } else if (e.getOperation() === PersistenceOperation.READ) {
                read += `${String(e.getLength())}@${String(e.getOffset())} `;
            }
        });

        // Action
        DoomTextureDefinitionPersistence.importPatchNames(input, bytes.size());

        // Assert: the count alone, and then one read for each name
        expectEq("patchNames:vsdk.toolkit.media.doom.DoomPatchNames@0 4@0 names:java.lang.String[]@4 8@4 8@12 ", read);
    });

    it("ATableWithoutTheNamesThatItCountsIsNotRead", () => {
        // Arrange: three names counted and one there, and a count that is no signed integer
        const counts = [3, 0xffffffff];

        for (const count of counts) {
            const bytes = new ArrayList<number>();
            addInt(bytes, count);
            addName(bytes, "WALL00_1");
            const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));

            // Action
            let message = "";
            try {
                DoomTextureDefinitionPersistence.importPatchNames(input, bytes.size());
            } catch (e) {
                if (!(e instanceof IOException)) {
                    throw e;
                }
                message = e.getMessage() ?? "";
            }

            // Assert
            expectEq("DoomTextureDefinitionPersistence: the count of patch names is not valid", message);
        }
    });

    it("ReadsATextureAndItsPatches", () => {
        // Arrange
        const patchNames = new DoomPatchNames();
        patchNames.add("FIRST");
        patchNames.add("SECOND");

        // Action
        const definitions = importDefinitions(oneTexture(1), patchNames);

        // Assert
        expectEq(1, definitions.size());
        const wall = definitions.get(0);
        expectEq("WALL", wall.getName());
        expectEq(16, wall.getWidth());
        expectEq(8, wall.getHeight());
        expectEq(1, wall.getPatches().size());
        expectEq("SECOND", wall.getPatches().get(0).getPatchName());
        expectEq(1, wall.getPatches().get(0).getPatchIndex());
        expectEq(-2, wall.getPatches().get(0).getOriginX());
        expectEq(1, wall.getPatches().get(0).getOriginY());
    });

    it("LabelsEachFieldAndTellsTheNameOfTheIndexOfAPatch", () => {
        // Arrange
        const patchNames = new DoomPatchNames();
        patchNames.add("FIRST");
        patchNames.add("SECOND");
        const bytes = oneTexture(1);
        let read = "";
        const input = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(Uint8Array.from(bytes)), (e) => {
            if (e.getOperation() === PersistenceOperation.LABEL_START) {
                read += `${String(e.getLabelName())}( `;
            } else if (e.getOperation() === PersistenceOperation.LABEL_END) {
                read += e.getValue() === null || e.getValue() === "" ? ") " : `'${String(e.getValue()!)}' ) `;
            } else if (e.getOperation() === PersistenceOperation.READ) {
                read += `${String(e.getLength())}@${String(e.getOffset())} `;
            } else {
                read += `${String(e.getOperation())} `;
            }
        });

        // Action
        DoomTextureDefinitionPersistence.importTextureDefinitions(input, bytes.size(), patchNames);

        // Assert: every field is one read, and nothing is sought
        expectEq(
            "textureDefinitions( 4@0 offsets( 4@4 ) textures( texture( 8@8 4@16 2@20 2@22 4@24 2@28 " +
                "patches( patch( 2@30 2@32 patchIndex( 2@34 '1: SECOND' ) 2@36 2@38 'SECOND at (-2, 1)' ) ) ) ) ) ",
            read,
        );
    });

    it("ReadsTheTexturesOfStrife", () => {
        // Arrange
        const patchNames = new DoomPatchNames();
        patchNames.add("FIRST");
        patchNames.add("SECOND");

        // Action
        const definitions = importDefinitions(texturesOfStrife(), patchNames);

        // Assert
        expectEq(2, definitions.size());
        expectEq("BRKGRY02", definitions.get(1).getName());
        expectEq(128, definitions.get(1).getHeight());
        expectEq(2, definitions.get(1).getPatches().size());
        expectEq(8, definitions.get(1).getPatches().get(1).getOriginX());
        expectEq("SECOND", definitions.get(1).getPatches().get(1).getPatchName());
    });

    it("ATextureOrAPatchOutOfTheLumpIsNotRead", () => {
        // Arrange: a texture after the end, and a texture with more patches than the lump
        const farTexture = oneTexture(0);
        farTexture.set(4, 40);
        const manyPatches = oneTexture(0);
        manyPatches.set(28, 2);
        const lumps = [farTexture, manyPatches];
        const expected = ["a texture is out of the lump", "a texture has patches out of the lump"];
        const patchNames = new DoomPatchNames();
        patchNames.add("FIRST");

        for (let i = 0; i < expected.length; i++) {
            // Action
            let message = "";
            try {
                importDefinitions(lumps[i]!, patchNames);
            } catch (e) {
                if (!(e instanceof IOException)) {
                    throw e;
                }
                message = e.getMessage() ?? "";
            }

            // Assert
            expectEq("DoomTextureDefinitionPersistence: " + expected[i]!, message);
        }
    });

    it("ATextureWhosePatchIsNotInPnamesIsNotRead", () => {
        // Arrange
        const patchNames = new DoomPatchNames();
        patchNames.add("FIRST");

        // Action
        let message = "";
        try {
            importDefinitions(oneTexture(5), patchNames);
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            message = e.getMessage() ?? "";
        }

        // Assert
        expectEq("DoomTextureDefinitionPersistence: a texture refers to a patch that PNAMES has not", message);
    });

    it("ReadsATextureOfDoom", (context: TestContext) => {
        // Arrange and action
        const doom = findDefinition("doom.wad", "STARTAN3");
        if (doom.getName().length === 0) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectEq(128, doom.getWidth());
        expectEq(128, doom.getHeight());
        expectEq(2, doom.getPatches().size());
    });
});
