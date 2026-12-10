package vsdk.toolkit.io.image.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.media.doom.DoomSpriteFrames;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectLt;

/**
The tests of DoomSpriteFramesPersistence, with their helpers.
*/
class DoomSpriteFramesPersistenceTest
{
    /**
    The frames of the sprites of a WAD file of the tests, or null when the file is not there
    */
    static DoomSpriteFrames importFrames(String fileName, ArrayList<String> sprites) throws IOException
    {
        final String path = DoomTestWads.pathOf(fileName);
        if ( !new File(path).isFile() ) {
            return null;
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        DoomSpriteFrames frames = DoomSpriteFramesPersistence.importSpriteFrames(in, directory, sprites);
        in.close();
        return frames;
    }

    @Test
    void readsTheFramesOfTheSpritesOfTheWeapons() throws IOException
    {
        // Arrange
        ArrayList<String> sprites = new ArrayList<String>();
        sprites.add("PISG");
        sprites.add("PISF");
        sprites.add("SHT2");

        // Action
        DoomSpriteFrames frames = importFrames("doom.wad", sprites);
        if ( frames == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: the 5 frames of the pistol and its flash, and no super shotgun in Doom; found without case; the
        // weapons hang under their position (a negative top offset)
        expectEq(6, frames.getCount());
        final int ready = frames.find("pisga0");
        expectGe(ready, 0);
        expectFalse(frames.getPicture(ready).isEmpty());
        expectLt(frames.getPicture(ready).getTopOffset(), 0);
        expectGe(frames.find("PISFA0"), 0);
        expectLt(frames.find("SHT2A0"), 0);
    }
}
