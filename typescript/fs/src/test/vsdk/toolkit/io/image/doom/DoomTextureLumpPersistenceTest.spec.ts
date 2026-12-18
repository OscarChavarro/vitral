// Port of java/base/src/test/vsdk/toolkit/io/image/doom/DoomTextureLumpPersistenceTest.java
import { describe, it, type TestContext } from "vitest";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { DoomTextureLumpPersistence } from "@vitral/base/vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence";
import { DoomTextureLump } from "@vitral/base/vsdk/toolkit/media/doom/DoomTextureLump";
import {
    expectEq,
    expectFalse,
    expectTrue,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../geometry/doom/wad/DoomTestWads.js";

/**
The tests of DoomTextureLumpPersistence, over doom.wad. They live in `@vitral/fs` because they read the WAD files of
the tests.
*/
describe("DoomTextureLumpPersistenceTest", () => {
    /**
    The texture of a lump of doom.wad, or null when the file is not there
    */
    const importTexture = (lumpName: string): DoomTextureLump | null => {
        const input = DoomTestWads.open(DoomTestWads.pathOf("doom.wad"));
        if (input === null) {
            return null;
        }
        try {
            const directory = WadArchivePersistence.importDirectory(input);
            return DoomTextureLumpPersistence.importTextureLump(input, directory, directory.findLump(lumpName));
        } finally {
            input.close();
        }
    };

    it("AnAnimatedFlatHasTheFramesOfItsAnimation", (context: TestContext) => {
        // Arrange and action
        const texture = importTexture("NUKAGE2");
        if (texture === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectEq(DoomTextureLump.FLAT, texture.getKind());
        expectTrue(texture.isAnimated());
        expectEq("NUKAGE", texture.getAnimationName());
        expectEq(3, texture.getFrameCount());
        expectEq(1, texture.getOwnFrame());
        expectEq("NUKAGE3", texture.getFrameName(2));
        expectEq(64, texture.getWidth());
        expectEq(64, texture.getHeight());
        expectEq(4096, texture.getByteSize());
    });

    it("AnAnimatedPatchHasThePatchesOfTheTexturesOfItsAnimation", (context: TestContext) => {
        // Arrange and action
        const texture = importTexture("WALL57_3");
        if (texture === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: SLADRIP1, 2 and 3 are made of WALL57_2, 3 and 4
        expectEq(DoomTextureLump.WALL_PATCH, texture.getKind());
        expectTrue(texture.isAnimated());
        expectEq("SLADRIP", texture.getAnimationName());
        expectEq(3, texture.getFrameCount());
        expectEq(1, texture.getOwnFrame());
        expectEq("SLADRIP2", texture.getFrameTexture(1));
        expectEq("WALL57_2", texture.getFrameName(0));
        expectEq("WALL57_4", texture.getFrameName(2));
        expectFalse(texture.getFrame(2).isEmpty());
    });

    it("AStillFlatHasOnlyItself", (context: TestContext) => {
        // Arrange and action
        const texture = importTexture("FLOOR4_8");
        if (texture === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectFalse(texture.isAnimated());
        expectEq(1, texture.getFrameCount());
        expectEq("FLOOR4_8", texture.getFrameName(0));
    });

    it("ALumpThatIsNotATextureIsRefused", (context: TestContext) => {
        // Arrange
        if (DoomTestWads.open(DoomTestWads.pathOf("doom.wad")) === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Action and assert
        let refused = false;
        try {
            importTexture("PLAYPAL");
        } catch {
            refused = true;
        }
        expectTrue(refused);
    });
});
