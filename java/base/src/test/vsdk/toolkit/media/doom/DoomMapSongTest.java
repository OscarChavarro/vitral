package vsdk.toolkit.media.doom;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class DoomMapSongTest
{
    @Test
    void givesTheSongOfEachMapOfTheGames()
    {
        expectEq("D_E1M5", DoomMapSong.lumpOf("E1M5"));
        expectEq("D_E3M9", DoomMapSong.lumpOf("e3m9"));
        expectEq("D_E3M4", DoomMapSong.lumpOf("E4M1"));
        expectEq("D_E3M2", DoomMapSong.lumpOf("E4M2"));
        expectEq("D_E1M9", DoomMapSong.lumpOf("E4M9"));
        expectEq("D_RUNNIN", DoomMapSong.lumpOf("MAP01"));
        expectEq("D_ULTIMA", DoomMapSong.lumpOf("MAP32"));
    }

    @Test
    void givesNothingForTheOtherNames()
    {
        expectTrue(DoomMapSong.lumpOf("E5M1") == null);
        expectTrue(DoomMapSong.lumpOf("E1M0") == null);
        expectTrue(DoomMapSong.lumpOf("MAP00") == null);
        expectTrue(DoomMapSong.lumpOf("MAP33") == null);
        expectTrue(DoomMapSong.lumpOf("THINGS") == null);
    }
}
