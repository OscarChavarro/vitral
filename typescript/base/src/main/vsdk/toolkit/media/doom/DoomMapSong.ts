/**
Port of `vsdk.toolkit.media.doom.DoomMapSong`.

The song of each map of the games of the Doom engine (S_Start): the one with the
name of the map in the episodes 1 to 3 of Doom, some of them again in the
episode 4, and a list of their own for the maps of Doom II.
*/
export class DoomMapSong {
    private static readonly PREFIX = "D_";
    private static readonly REPEATED_EPISODE = "4";
    private static readonly SONGS_OF_THE_REPEATED_EPISODE: readonly string[] = [
        "E3M4",
        "E3M2",
        "E3M3",
        "E1M5",
        "E2M7",
        "E2M4",
        "E2M6",
        "E2M5",
        "E1M9",
    ];
    private static readonly SONGS_WITHOUT_EPISODES: readonly string[] = [
        "RUNNIN",
        "STALKS",
        "COUNTD",
        "BETWEE",
        "DOOM",
        "THE_DA",
        "SHAWN",
        "DDTBLU",
        "IN_CIT",
        "DEAD",
        "STLKS2",
        "THEDA2",
        "DOOM2",
        "DDTBL2",
        "RUNNI2",
        "DEAD2",
        "STLKS3",
        "ROMERO",
        "SHAWN2",
        "MESSAG",
        "COUNT2",
        "DDTBL3",
        "AMPIE",
        "THEDA3",
        "ADRIAN",
        "MESSG2",
        "ROMER2",
        "TENSE",
        "SHAWN3",
        "OPENIN",
        "EVIL",
        "ULTIMA",
    ];

    private constructor() {}

    /**
    The lump of the song of a map (D_E1M1 for E1M1, D_RUNNIN for MAP01), or null
    for a name that is not of a map of the games
    */
    public static lumpOf(mapName: string): string | null {
        const name = mapName.toUpperCase();
        if (/^E[1-4]M[1-9]$/.test(name)) {
            const song =
                name.charAt(1) === DoomMapSong.REPEATED_EPISODE
                    ? DoomMapSong.SONGS_OF_THE_REPEATED_EPISODE[Number(name.charAt(3)) - 1]!
                    : name;
            return DoomMapSong.PREFIX + song;
        }
        if (/^MAP[0-9][0-9]$/.test(name)) {
            const song = DoomMapSong.SONGS_WITHOUT_EPISODES[Number(name.substring(3)) - 1];
            return song === undefined ? null : DoomMapSong.PREFIX + song;
        }
        return null;
    }
}
