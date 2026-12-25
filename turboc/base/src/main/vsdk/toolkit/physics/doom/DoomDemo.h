#ifndef __VSDK_DOOM_DEMO__
#define __VSDK_DOOM_DEMO__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/physics/doom/DoomTicCommand.h"

/**
A demo of the Doom engine (the DEMO* lumps, the .lmp files): the version of
the engine that recorded it, the game that it starts (the skill, the episode,
the map and the options), the players in the game, and the commands of each
tic, one for each player in the game in the order of the players.
*/
class DoomDemo
{
  public:
    enum { MAXIMUM_PLAYERS = 4 };
    /// The version of the demos recorded before Doom 1.4, which keep neither their version nor the options
    enum { NO_VERSION = -1 };
    /// The version of the demos with turns of 16 bits ("Doom 1.91", the -longtics of Chocolate Doom)
    enum { LONG_TICS_VERSION = 111 };

  private:
    long version;
    long skill;
    long episode;
    long map;
    long deathmatch;
    BOOLEAN respawn;
    BOOLEAN fast;
    BOOLEAN noMonsters;
    long consolePlayer;
    BOOLEAN playing[MAXIMUM_PLAYERS];
    ArrayList<DoomTicCommand> commands;

  public:
    /**
    The options are 0 when the version is NO_VERSION. playing has
    MAXIMUM_PLAYERS elements; commands has the commands of each tic, one for
    each player that plays
    */
    /// BORROW: `inPlayingRef`: valid during the call; never deleted here.
    DoomDemo(long inVersion, long inSkill, long inEpisode, long inMap, long inDeathmatch, BOOLEAN inRespawn,
             BOOLEAN inFast, BOOLEAN inNoMonsters, long inConsolePlayer, const BOOLEAN *inPlayingRef,
             const ArrayList<DoomTicCommand> &inCommands);

    long getVersion() const;
    long getSkill() const;
    long getEpisode() const;
    long getMap() const;
    String getMapName(BOOLEAN withEpisodes) const;
    long getDeathmatch() const;
    BOOLEAN isRespawn() const;
    BOOLEAN isFast() const;
    BOOLEAN isNoMonsters() const;
    long getConsolePlayer() const;
    BOOLEAN isPlaying(long player) const;
    long getPlayerCount() const;
    long getPlayerIndex(long player) const;
    long getTicCount() const;
    const DoomTicCommand &getCommand(long tic, long playerIndex) const;
};

/**
The version that recorded the demo: 109 for Doom 1.9, LONG_TICS_VERSION
or NO_VERSION
*/
inline long DoomDemo::getVersion() const
{
    return version;
}

/**
From 0 (I'm too young to die) to 4 (Nightmare!)
*/
inline long DoomDemo::getSkill() const
{
    return skill;
}

/**
The episode, from 1, or 1 in Doom II
*/
inline long DoomDemo::getEpisode() const
{
    return episode;
}

inline long DoomDemo::getMap() const
{
    return map;
}

/**
0 for a cooperative game, 1 for deathmatch, 2 for altdeath
*/
inline long DoomDemo::getDeathmatch() const
{
    return deathmatch;
}

inline BOOLEAN DoomDemo::isRespawn() const
{
    return respawn;
}

inline BOOLEAN DoomDemo::isFast() const
{
    return fast;
}

inline BOOLEAN DoomDemo::isNoMonsters() const
{
    return noMonsters;
}

/**
The player whose view the demo shows
*/
inline long DoomDemo::getConsolePlayer() const
{
    return consolePlayer;
}

inline BOOLEAN DoomDemo::isPlaying(long player) const
{
    return playing[player];
}

inline long DoomDemo::getTicCount() const
{
    return ((long)(commands.size())) / getPlayerCount();
}

/**
The command of a tic for the player number playerIndex among the ones
that play (getPlayerIndex)
*/
inline const DoomTicCommand &DoomDemo::getCommand(long tic, long playerIndex) const
{
    return commands.get(tic * getPlayerCount() + playerIndex);
}

#endif
