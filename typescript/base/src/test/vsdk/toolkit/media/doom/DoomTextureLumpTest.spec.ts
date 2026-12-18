// Port of java/base/src/test/vsdk/toolkit/media/doom/DoomTextureLumpTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { DoomTextureLumpTestTextures } from "./DoomTextureLumpTestTextures.js";

describe("DoomTextureLumpTest", () => {
    it("AnAnimatedFlatStartsAtItsOwnFrame", () => {
        // Arrange
        const texture = DoomTextureLumpTestTextures.animatedFlat();

        // Action and assert: a frame each 8 tics, from NUKAGE2, and back to NUKAGE1 after NUKAGE3
        expectTrue(texture.isAnimated());
        expectEq("FLAT", texture.getKindName());
        expectEq(3, texture.getFrameCount());
        expectEq(1, texture.getFrameAt(0));
        expectEq(1, texture.getFrameAt(7));
        expectEq(2, texture.getFrameAt(8));
        expectEq(0, texture.getFrameAt(16));
        expectEq(1, texture.getFrameAt(24));
        expectEq("NUKAGE3", texture.getFrameName(2));
        expectEq("", texture.getFrameTexture(2));
        expectEq(4, texture.getWidth());
    });

    it("ATextureWithoutAnimationAlwaysShowsItself", () => {
        // Arrange
        const texture = DoomTextureLumpTestTextures.stillWallPatch(64, 128);

        // Action and assert
        expectFalse(texture.isAnimated());
        expectEq("WALL PATCH", texture.getKindName());
        expectEq(0, texture.getFrameAt(1000));
        expectEq(64, texture.getWidth());
        expectEq(128, texture.getHeight());
        expectEq(4360, texture.getByteSize());
    });

    it("AnAnimatedPatchKnowsTheWallTextureOfEachFrame", () => {
        // Arrange
        const texture = DoomTextureLumpTestTextures.animatedWallPatch();

        // Action and assert
        expectTrue(texture.isAnimated());
        expectEq("SLADRIP2", texture.getFrameTexture(texture.getOwnFrame()));
        expectEq("WALL57_4", texture.getFrameName(2));
    });

    it("ASpriteKnowsItsAngleAndTheLetterAndTheMirrorOfEachFrame", () => {
        // Arrange
        const sprite = DoomTextureLumpTestTextures.animatedSprite();
        const flat = DoomTextureLumpTestTextures.animatedFlat();

        // Action and assert
        expectEq("SPRITE", sprite.getKindName());
        expectTrue(sprite.isAnimated());
        expectEq(8, sprite.getAngle());
        expectTrue(sprite.isFrameMirrored(0));
        expectFalse(sprite.isFrameMirrored(1));
        expectEq("A", sprite.getFrameLetter(0));
        expectEq("E", sprite.getFrameLetter(1));
        expectEq(0, flat.getAngle());
        expectEq("", flat.getFrameLetter(0));
        expectFalse(flat.isFrameMirrored(0));
    });
});
