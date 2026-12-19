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

    it("APictureOfTheHudHasOnlyItselfAndItsOffsets", (context: TestContext) => {
        // Arrange and action: the face of the player with all the health, looking ahead
        const texture = importTexture("STFST01");
        if (texture === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectEq(DoomTextureLump.HUD, texture.getKind());
        expectFalse(texture.isAnimated());
        expectEq(1, texture.getFrameCount());
        expectEq("STFST01", texture.getFrameName(0));
        expectEq(24, texture.getWidth());
        expectEq(29, texture.getHeight());
        expectEq(-5, texture.getPicture().getLeftOffset());
        expectEq(-2, texture.getPicture().getTopOffset());
    });

    it("ASpriteHasTheFramesOfItsSpriteSeenFromItsAngle", (context: TestContext) => {
        // Arrange and action
        const sprite = importTexture("TROOA2A8");
        const death = importTexture("TROOI0");
        if (sprite === null || death === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: the frames A to H from the angle 2 and I to U, of every angle; I0 is seen from the front
        expectEq(DoomTextureLump.SPRITE, sprite.getKind());
        expectTrue(sprite.isAnimated());
        expectEq("TROO", sprite.getAnimationName());
        expectEq(2, sprite.getAngle());
        expectEq(21, sprite.getFrameCount());
        expectEq(0, sprite.getOwnFrame());
        expectEq("TROOB2B8", sprite.getFrameName(1));
        expectEq("TROOI0", sprite.getFrameName(8));
        expectEq("U", sprite.getFrameLetter(20));
        expectEq(40, sprite.getWidth());
        expectEq(55, sprite.getHeight());
        expectEq(17, sprite.getPicture().getLeftOffset());
        expectEq(50, sprite.getPicture().getTopOffset());
        expectEq(1564, sprite.getByteSize());
        expectEq(1, death.getAngle());
        expectEq(8, death.getOwnFrame());
        expectEq("TROOA1", death.getFrameName(0));
    });

    it("ASpriteFromTheSecondAngleOfANameHasItsPictureMirrored", (context: TestContext) => {
        // Arrange and action: SARGE8, whose frames A to D are the second pictures of SARGA2A8 to SARGD2D8
        const sprite = importTexture("SARGE8");
        const front = importTexture("SARGA2A8");
        if (sprite === null || front === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: the picture of 59 texels with its origin at 29 is mirrored with its origin at 59 - 29
        expectEq(8, sprite.getAngle());
        expectEq(14, sprite.getFrameCount());
        expectEq(4, sprite.getOwnFrame());
        expectEq("SARGA2A8", sprite.getFrameName(0));
        expectEq("A", sprite.getFrameLetter(0));
        expectTrue(sprite.isFrameMirrored(0));
        expectFalse(sprite.isFrameMirrored(4));
        expectEq(30, sprite.getFrame(0).getLeftOffset());
        const y = Math.floor(front.getHeight() / 2);
        for (let x = 0; x < front.getWidth(); x++) {
            expectEq(front.getPicture().isOpaque(x, y), sprite.getFrame(0).isOpaque(front.getWidth() - 1 - x, y));
        }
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
