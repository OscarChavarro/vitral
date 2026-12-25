package vsdk.toolkit.io.image.doom;

import java.io.File;
import java.io.IOException;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.media.doom.DoomTextureLump;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomTextureLumpPersistence, over doom.wad.
*/
class DoomTextureLumpPersistenceTest
{
    /**
    The texture of a lump of doom.wad, or null when the file is not there
    */
    static DoomTextureLump importTexture(String lumpName) throws IOException
    {
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            return null;
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        try {
            final WadDirectory directory = WadArchivePersistence.importDirectory(in);
            return DoomTextureLumpPersistence.importTextureLump(in, directory, directory.findLump(lumpName));
        }
        finally {
            in.close();
        }
    }

    @Test
    void anAnimatedFlatHasTheFramesOfItsAnimation() throws IOException
    {
        // Arrange and action
        final DoomTextureLump texture = importTexture("NUKAGE2");
        if ( texture == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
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
    }

    @Test
    void anAnimatedPatchHasThePatchesOfTheTexturesOfItsAnimation() throws IOException
    {
        // Arrange and action
        final DoomTextureLump texture = importTexture("WALL57_3");
        if ( texture == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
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
    }

    @Test
    void aStillFlatHasOnlyItself() throws IOException
    {
        // Arrange and action
        final DoomTextureLump texture = importTexture("FLOOR4_8");
        if ( texture == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectFalse(texture.isAnimated());
        expectEq(1, texture.getFrameCount());
        expectEq("FLOOR4_8", texture.getFrameName(0));
    }

    @Test
    void aPictureOfTheHudHasOnlyItselfAndItsOffsets() throws IOException
    {
        // Arrange and action: the face of the player with all the health, looking ahead
        final DoomTextureLump texture = importTexture("STFST01");
        if ( texture == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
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
    }

    @Test
    void aSpriteHasTheFramesOfItsSpriteSeenFromItsAngle() throws IOException
    {
        // Arrange and action
        final DoomTextureLump sprite = importTexture("TROOA2A8");
        final DoomTextureLump death = importTexture("TROOI0");
        if ( sprite == null || death == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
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
    }

    @Test
    void aSpriteFromTheSecondAngleOfANameHasItsPictureMirrored() throws IOException
    {
        // Arrange and action: SARGE8, whose frames A to D are the second pictures of SARGA2A8 to SARGD2D8
        final DoomTextureLump sprite = importTexture("SARGE8");
        final DoomTextureLump front = importTexture("SARGA2A8");
        if ( sprite == null || front == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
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
        final int y = front.getHeight() / 2;
        for ( int x = 0; x < front.getWidth(); x++ ) {
            expectEq(front.getPicture().isOpaque(x, y), sprite.getFrame(0).isOpaque(front.getWidth() - 1 - x, y));
        }
    }

    @Test
    void aLumpThatIsNotATextureIsRefused() throws IOException
    {
        // Arrange
        if ( !new File(DoomTestWads.pathOf("doom.wad")).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Action and assert
        boolean refused = false;
        try {
            importTexture("PLAYPAL");
        }
        catch ( IOException e ) {
            refused = true;
        }
        expectTrue(refused);
    }

    @Test
    void aPictureOfTheGuiOrOfAFontHasOnlyItself() throws IOException
    {
        // Arrange and action: the title of the game, and the character '!' of its font
        final DoomTextureLump title = importTexture("TITLEPIC");
        final DoomTextureLump character = importTexture("STCFN033");
        if ( title == null || character == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: the title covers the screen of the game
        expectEq(DoomTextureLump.GUI, title.getKind());
        expectFalse(title.isAnimated());
        expectEq("TITLEPIC", title.getFrameName(0));
        expectEq(320, title.getWidth());
        expectEq(200, title.getHeight());
        expectEq(DoomTextureLump.FONT, character.getKind());
        expectEq(1, character.getFrameCount());
        expectFalse(character.getPicture().isEmpty());
    }

    @Test
    void aPatchOfNoAnimationHasOnlyItself() throws IOException
    {
        // Arrange and action
        final DoomTextureLump texture = importTexture("DOOR2_1");
        if ( texture == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectEq(DoomTextureLump.WALL_PATCH, texture.getKind());
        expectFalse(texture.isAnimated());
        expectEq(1, texture.getFrameCount());
        expectEq("DOOR2_1", texture.getFrameName(0));
    }
}
