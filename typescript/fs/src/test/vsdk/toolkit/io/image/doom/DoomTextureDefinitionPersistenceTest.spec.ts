// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistenceTest.cpp
import { describe, it, type TestContext } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomTextureDefinitionPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence";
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

    const importDefinitions = (
        bytes: ArrayList<number>,
        patchNames: ArrayList<string>,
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
        expectEq(2, names.size());
        expectEq("WALL00_1", names.get(0));
        expectEq("DOOR2", names.get(1));
    });

    it("ReadsATextureAndItsPatches", () => {
        // Arrange
        const patchNames = new ArrayList<string>();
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
        expectEq(-2, wall.getPatches().get(0).getOriginX());
        expectEq(1, wall.getPatches().get(0).getOriginY());
    });

    it("ATextureWhosePatchIsNotInPnamesIsNotRead", () => {
        // Arrange
        const patchNames = new ArrayList<string>();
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
