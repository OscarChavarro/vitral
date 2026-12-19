// Port of java/base/src/test/vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistenceTest.java
import { describe, it, type TestContext } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomTextureCompositionPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistence";
import type { DoomTextureComposition } from "@vitral/base/vsdk/toolkit/media/doom/DoomTextureComposition";
import { expectEq, expectTrue } from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomTextureCompositionPersistence, over doom.wad. They live in `@vitral/fs` because they read the WAD
files of the tests.
*/
describe("DoomTextureCompositionPersistenceTest", () => {
    const importComposition = (context: TestContext, lump: string, texture: number): DoomTextureComposition => {
        const input = DoomTestWads.open(DoomTestWads.pathOf("doom.wad"));
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        try {
            const directory = WadArchivePersistence.importDirectory(input);
            return DoomTextureCompositionPersistence.importComposition(input, directory, lump, texture);
        } finally {
            input.close();
        }
    };

    it("ReadsATextureWithThePictureOfEachOfItsPatches", (context: TestContext) => {
        // Action
        const door = importComposition(context, "TEXTURE1", 1);

        // Assert: W13_1 is there four times, and is read once
        expectEq("BIGDOOR1", door.getDefinition().getName());
        expectEq(1, door.getIndex());
        expectEq(128, door.getTexture().getWidth());
        expectEq(96, door.getTexture().getHeight());
        expectEq(5, door.getPatchCount());
        expectEq("DOOR2_1", door.getPlacement(2).getPatchName());
        expectEq(2, door.getPlacement(2).getPatchIndex());
        expectEq(17, door.getPlacement(2).getOriginX());
        expectEq(96, door.getPatchPicture(2).getWidth());
        expectTrue(door.getPatchPicture(0) === door.getPatchPicture(4));
    });

    it("ATextureThatTheLumpHasNotIsNotRead", (context: TestContext) => {
        // Action
        let message = "";
        try {
            importComposition(context, "TEXTURE1", 125);
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            message = e.getMessage() ?? "";
        }

        // Assert
        expectEq("DoomTextureCompositionPersistence: TEXTURE1 has no texture 125", message);
    });
});
