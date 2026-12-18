package vsdk.toolkit.media.doom;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomTextureLump.
*/
class DoomTextureLumpTest
{
    @Test
    void anAnimatedFlatStartsAtItsOwnFrame()
    {
        // Arrange
        final DoomTextureLump texture = DoomTextureLumpTestTextures.animatedFlat();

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
    }

    @Test
    void aTextureWithoutAnimationAlwaysShowsItself()
    {
        // Arrange
        final DoomTextureLump texture = DoomTextureLumpTestTextures.stillWallPatch(64, 128);

        // Action and assert
        expectFalse(texture.isAnimated());
        expectEq("WALL PATCH", texture.getKindName());
        expectEq(0, texture.getFrameAt(1000));
        expectEq(64, texture.getWidth());
        expectEq(128, texture.getHeight());
        expectEq(4360, texture.getByteSize());
    }

    @Test
    void anAnimatedPatchKnowsTheWallTextureOfEachFrame()
    {
        // Arrange
        final DoomTextureLump texture = DoomTextureLumpTestTextures.animatedWallPatch();

        // Action and assert
        expectTrue(texture.isAnimated());
        expectEq("SLADRIP2", texture.getFrameTexture(texture.getOwnFrame()));
        expectEq("WALL57_4", texture.getFrameName(2));
    }

    @Test
    void aSpriteKnowsItsAngleAndTheLetterAndTheMirrorOfEachFrame()
    {
        // Arrange
        final DoomTextureLump sprite = DoomTextureLumpTestTextures.animatedSprite();
        final DoomTextureLump flat = DoomTextureLumpTestTextures.animatedFlat();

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
    }
}
