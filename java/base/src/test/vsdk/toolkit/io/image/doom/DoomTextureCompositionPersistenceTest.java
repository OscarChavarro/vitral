package vsdk.toolkit.io.image.doom;

import java.io.File;
import java.io.IOException;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.media.doom.DoomTextureComposition;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomTextureCompositionPersistence, over doom.wad.
*/
class DoomTextureCompositionPersistenceTest
{
    private static DoomTextureComposition importComposition(String lump, int texture) throws IOException
    {
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        try {
            final WadDirectory directory = WadArchivePersistence.importDirectory(in);
            return DoomTextureCompositionPersistence.importComposition(in, directory, lump, texture);
        }
        finally {
            in.close();
        }
    }

    @Test
    void readsATextureWithThePictureOfEachOfItsPatches() throws IOException
    {
        // Action
        final DoomTextureComposition door = importComposition("TEXTURE1", 1);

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
        expectTrue(door.getPatchPicture(0) == door.getPatchPicture(4));
    }

    @Test
    void aTextureThatTheLumpHasNotIsNotRead() throws IOException
    {
        // Action
        String message = "";
        try {
            importComposition("TEXTURE1", 125);
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomTextureCompositionPersistence: TEXTURE1 has no texture 125", message);
    }

    @Test
    void aLumpThatTheWadHasNotIsReported()
    {
        // Action
        String message = "";
        try {
            importComposition("TEXTURE9", 0);
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomTextureCompositionPersistence: the WAD has no lump TEXTURE9", message);
    }
}
