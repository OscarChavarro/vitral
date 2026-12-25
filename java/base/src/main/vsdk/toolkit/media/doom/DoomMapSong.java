package vsdk.toolkit.media.doom;

import java.util.Locale;

/**
The song of each map of the games of the Doom engine (S_Start): the one with the
name of the map in the episodes 1 to 3 of Doom, some of them again in the
episode 4, and a list of their own for the maps of Doom II.
*/
public final class DoomMapSong
{
    private static final String PREFIX = "D_";
    private static final int REPEATED_EPISODE = 4;
    /// BORROW: constant.
    private static final String[] SONGS_OF_THE_REPEATED_EPISODE = {
        "E3M4", "E3M2", "E3M3", "E1M5", "E2M7", "E2M4", "E2M6", "E2M5", "E1M9"
    };
    /// BORROW: constant.
    private static final String[] SONGS_WITHOUT_EPISODES = {
        "RUNNIN", "STALKS", "COUNTD", "BETWEE", "DOOM", "THE_DA", "SHAWN", "DDTBLU",
        "IN_CIT", "DEAD", "STLKS2", "THEDA2", "DOOM2", "DDTBL2", "RUNNI2", "DEAD2",
        "STLKS3", "ROMERO", "SHAWN2", "MESSAG", "COUNT2", "DDTBL3", "AMPIE", "THEDA3",
        "ADRIAN", "MESSG2", "ROMER2", "TENSE", "SHAWN3", "OPENIN", "EVIL", "ULTIMA"
    };

    private DoomMapSong()
    {
    }

    /**
    The lump of the song of a map (D_E1M1 for E1M1, D_RUNNIN for MAP01), or null
    for a name that is not of a map of the games
    */
    public static String lumpOf(String mapName)
    {
        final String name = mapName.toUpperCase(Locale.ROOT);
        if ( name.matches("E[1-4]M[1-9]") ) {
            final int map = name.charAt(3) - '1';
            return PREFIX + (name.charAt(1) - '0' == REPEATED_EPISODE ? SONGS_OF_THE_REPEATED_EPISODE[map] : name);
        }
        if ( name.matches("MAP[0-9][0-9]") ) {
            final int map = Integer.parseInt(name.substring(3)) - 1;
            return map < 0 || map >= SONGS_WITHOUT_EPISODES.length ? null : PREFIX + SONGS_WITHOUT_EPISODES[map];
        }
        return null;
    }
}
