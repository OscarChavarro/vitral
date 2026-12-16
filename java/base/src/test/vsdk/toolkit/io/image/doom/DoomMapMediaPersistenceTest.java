package vsdk.toolkit.io.image.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.media.doom.DoomMapMedia;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomMapMediaPersistence, with their helpers.
*/
class DoomMapMediaPersistenceTest
{
    /**
    The media of a map of a WAD file of the tests, or null when the file is not there
    */
    static DoomMapMedia importMedia(String fileName, String mapName, DoomSkyBackground sky) throws IOException
    {
        final String path = DoomTestWads.pathOf(fileName);
        if ( !new File(path).isFile() ) {
            return null;
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final DoomMap map = DoomMapPersistence.importMap(in, directory, directory.findLump(mapName), sky);
        DoomMapMedia media = DoomMapMediaPersistence.importMedia(in, directory, map);
        in.close();
        return media;
    }

    /**
    The count of names whose picture is empty
    */
    static int countEmpty(DoomMapMedia media, boolean textures)
    {
        final ArrayList<String> names = textures ? media.getTextureNames() : media.getFlatNames();
        int count = 0;
        for ( int i = 0; i < names.size(); i++ ) {
            if ( (textures ? media.getTexture(names.get(i)) : media.getFlat(names.get(i))).isEmpty() ) {
                count++;
            }
        }
        return count;
    }

    @Test
    void readsTheTexturesTheFlatsAndTheSkyOfAMap() throws IOException
    {
        // Arrange and action
        DoomMapMedia media = importMedia("doom.wad", "E1M1", new DoomSkyBackground("F_SKY1", "SKY1"));
        if ( media == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Assert: every texture and flat is there, without the flat of the sky;
        // the bars of BRNBIGL show what is behind them; names are found without case
        expectEq(34, media.getTextureNames().size());
        expectEq(0, countEmpty(media, true));
        expectEq(0, countEmpty(media, false));
        expectTrue(media.getFlat("F_SKY1").isEmpty());
        expectEq(64, media.getFlat("nukage3").getWidth());
        expectEq(128, media.getTexture("STARTAN3").getWidth());
        expectFalse(media.getTexture("STARTAN3").hasTransparency());
        expectTrue(media.getTexture("BRNBIGL").hasTransparency());
        expectTrue(media.getTexture("-").isEmpty());
        expectEq(256, media.getSky().getWidth());
        expectEq(128, media.getSky().getHeight());
        expectEq(256, media.getPalette().size());
    }

    @Test
    void readsAllTheFramesOfTheAnimationsOfAMap() throws IOException
    {
        // Arrange and action: E1M1 names only NUKAGE3, and E1M2 only SLADRIP2
        DoomMapMedia first = importMedia("doom.wad", "E1M1", new DoomSkyBackground("F_SKY1", "SKY1"));
        DoomMapMedia second = importMedia("doom.wad", "E1M2", new DoomSkyBackground("F_SKY1", "SKY1"));
        if ( first == null || second == null ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectEq(1, first.getAnimations().size());
        expectEq(3, first.findAnimation("NUKAGE3", true).getNames().size());
        expectEq("NUKAGE1", first.findAnimation("NUKAGE3", true).getNameAt("NUKAGE3", 8));
        expectFalse(first.getFlat("NUKAGE1").isEmpty());
        expectFalse(first.getFlat("NUKAGE2").isEmpty());
        expectTrue(first.findAnimation("NUKAGE3", false) == null);
        expectTrue(first.findAnimation("STARTAN3", false) == null);
        expectEq("SLADRIP3", second.findAnimation("SLADRIP2", false).getNameAt("SLADRIP2", 8));
        expectFalse(second.getTexture("SLADRIP1").isEmpty());
    }
}
