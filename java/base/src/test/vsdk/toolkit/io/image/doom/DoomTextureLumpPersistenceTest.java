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
}
