#include <stdio.h>

#include "vsdk/toolkit/physics/doom/DoomDemo.h"

DoomDemo::DoomDemo(long inVersion, long inSkill, long inEpisode, long inMap, long inDeathmatch, BOOLEAN inRespawn,
                   BOOLEAN inFast, BOOLEAN inNoMonsters, long inConsolePlayer, const BOOLEAN *inPlayingRef,
                   const ArrayList<DoomTicCommand> &inCommands)
    : version(inVersion), skill(inSkill), episode(inEpisode), map(inMap), deathmatch(inDeathmatch),
      respawn(inRespawn), fast(inFast), noMonsters(inNoMonsters), consolePlayer(inConsolePlayer),
      commands(inCommands)
{
    long i;

    for (i = 0; i < MAXIMUM_PLAYERS; i++)
    {
        playing[i] = inPlayingRef[i];
    }
}

/**
The name of the map of the demo: ExMy in the games of episodes (Doom,
The Ultimate Doom), MAPxx in the others (Doom II, Final Doom)
*/
String DoomDemo::getMapName(BOOLEAN withEpisodes) const
{
    char name[32];

    if (withEpisodes)
    {
        sprintf(name, "E%ldM%ld", episode, map);
    }
    else
    {
        sprintf(name, "MAP%02ld", map);
    }
    return String(name);
}

long DoomDemo::getPlayerCount() const
{
    long count = 0;
    long i;

    for (i = 0; i < MAXIMUM_PLAYERS; i++)
    {
        count += playing[i] ? 1 : 0;
    }
    return count;
}

/**
The position of a player among the ones that play, the index of its
commands in a tic (0 for a player that does not play)
*/
long DoomDemo::getPlayerIndex(long player) const
{
    long index = 0;
    long i;

    for (i = 0; i < player; i++)
    {
        index += playing[i] ? 1 : 0;
    }
    return playing[player] ? index : 0;
}
