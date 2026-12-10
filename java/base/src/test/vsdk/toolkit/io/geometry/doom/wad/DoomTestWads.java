package vsdk.toolkit.io.geometry.doom.wad;

import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
The WAD files that the tests read, in the folder etc/wad of the repository, where the user copies them: VITRAL does
not distribute any. They are doom.wad, the IWAD of The Ultimate Doom, and doomShareware.wad, freedoom1.wad of
Freedoom (https://freedoom.github.io/) renamed. A test that does not find its WAD file is skipped, with a message
that says where to copy it.
*/
public final class DoomTestWads
{
    private DoomTestWads()
    {
    }

    /**
    The folder of the WAD files of the tests, etc/wad of the repository
    */
    public static String folder()
    {
        return vitralRepositoryRoot() + "/etc/wad";
    }

    /**
    The path of a WAD file of the tests
    */
    public static String pathOf(String fileName)
    {
        return folder() + "/" + fileName;
    }

    /**
    The message of a test skipped because its WAD file is not there
    */
    public static String notFound(String fileName)
    {
        return pathOf(fileName) + " not found: copy your WAD files (doom.wad of The Ultimate Doom; doomShareware.wad, " +
            "which is freedoom1.wad of Freedoom) to the folder " + folder() + " to run this test";
    }
}
