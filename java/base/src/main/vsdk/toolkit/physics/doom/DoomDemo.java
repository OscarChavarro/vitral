package vsdk.toolkit.physics.doom;

import java.util.ArrayList;

/**
A demo of the Doom engine (the DEMO* lumps, the .lmp files): the version of
the engine that recorded it, the game that it starts (the skill, the episode,
the map and the options), the players in the game, and the commands of each
tic, one for each player in the game in the order of the players.
*/
public class DoomDemo
{
    public static final int MAXIMUM_PLAYERS = 4;
    /// The version of the demos recorded before Doom 1.4, which keep neither their version nor the options
    public static final int NO_VERSION = -1;
    /// The version of the demos with turns of 16 bits ("Doom 1.91", the -longtics of Chocolate Doom)
    public static final int LONG_TICS_VERSION = 111;

    private final int version;
    private final int skill;
    private final int episode;
    private final int map;
    private final int deathmatch;
    private final boolean respawn;
    private final boolean fast;
    private final boolean noMonsters;
    private final int consolePlayer;
    private final boolean[] playing;
    private final ArrayList<DoomTicCommand> commands;

    /**
    The options are 0 when the version is NO_VERSION. playing has
    MAXIMUM_PLAYERS elements; commands has the commands of each tic, one for
    each player that plays
    */
    /// BORROW: `inPlayingRef`: valid during the call.
    public DoomDemo(int inVersion, int inSkill, int inEpisode, int inMap, int inDeathmatch, boolean inRespawn,
                    boolean inFast, boolean inNoMonsters, int inConsolePlayer, boolean[] inPlayingRef,
                    ArrayList<DoomTicCommand> inCommands)
    {
        version = inVersion;
        skill = inSkill;
        episode = inEpisode;
        map = inMap;
        deathmatch = inDeathmatch;
        respawn = inRespawn;
        fast = inFast;
        noMonsters = inNoMonsters;
        consolePlayer = inConsolePlayer;
        playing = inPlayingRef.clone();
        commands = new ArrayList<DoomTicCommand>(inCommands);
    }

    /**
    The version that recorded the demo: 109 for Doom 1.9, LONG_TICS_VERSION
    or NO_VERSION
    */
    public int getVersion()
    {
        return version;
    }

    /**
    From 0 (I'm too young to die) to 4 (Nightmare!)
    */
    public int getSkill()
    {
        return skill;
    }

    /**
    The episode, from 1, or 1 in Doom II
    */
    public int getEpisode()
    {
        return episode;
    }

    public int getMap()
    {
        return map;
    }

    /**
    The name of the map of the demo: ExMy in the games of episodes (Doom,
    The Ultimate Doom), MAPxx in the others (Doom II, Final Doom)
    */
    public String getMapName(boolean withEpisodes)
    {
        return withEpisodes ? "E" + episode + "M" + map : String.format("MAP%02d", map);
    }

    /**
    0 for a cooperative game, 1 for deathmatch, 2 for altdeath
    */
    public int getDeathmatch()
    {
        return deathmatch;
    }

    public boolean isRespawn()
    {
        return respawn;
    }

    public boolean isFast()
    {
        return fast;
    }

    public boolean isNoMonsters()
    {
        return noMonsters;
    }

    /**
    The player whose view the demo shows
    */
    public int getConsolePlayer()
    {
        return consolePlayer;
    }

    public boolean isPlaying(int player)
    {
        return playing[player];
    }

    public int getPlayerCount()
    {
        int count = 0;
        for ( int i = 0; i < MAXIMUM_PLAYERS; i++ ) {
            count += playing[i] ? 1 : 0;
        }
        return count;
    }

    /**
    The position of a player among the ones that play, the index of its
    commands in a tic (0 for a player that does not play)
    */
    public int getPlayerIndex(int player)
    {
        int index = 0;
        for ( int i = 0; i < player; i++ ) {
            index += playing[i] ? 1 : 0;
        }
        return playing[player] ? index : 0;
    }

    public int getTicCount()
    {
        return commands.size() / getPlayerCount();
    }

    /**
    The command of a tic for the player number playerIndex among the ones
    that play (getPlayerIndex)
    */
    public DoomTicCommand getCommand(int tic, int playerIndex)
    {
        return commands.get(tic * getPlayerCount() + playerIndex);
    }
}
