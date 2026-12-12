#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"

const char *const DoomDemoPersistence::DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
const char *const DoomDemoPersistence::PLAYERS_TYPE = "boolean[]";
const char *const DoomDemoPersistence::COMMANDS_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand[]";
const char *const DoomDemoPersistence::COMMAND_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand";

DoomDemo *DoomDemoPersistence::importDemo(PersistenceElement &in, long length, String *outProblem)
{
    PersistenceLabel *label;
    DoomDemo *demo;

    *outProblem = "";
    if (length < 1)
    {
        *outProblem = "DoomDemoPersistence: the lump is empty";
        return NULL;
    }
    label = in.startLabel(DEMO_TYPE, "demo");
    demo = importFields(in, length, outProblem);
    in.endLabel(label);
    return demo;
}

BOOLEAN DoomDemoPersistence::read(int status, String *outProblem)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblem = "DoomDemoPersistence: can not read the lump";
        return FALSE;
    }
    return TRUE;
}

DoomDemo *DoomDemoPersistence::importFields(PersistenceElement &in, long length, String *outProblem)
{
    BOOLEAN playing[DoomDemo::MAXIMUM_PLAYERS];
    ArrayList<DoomTicCommand> commands;
    BOOLEAN ended;
    int version = 0;

    // Before Doom 1.4 the first byte is the skill, and the demo keeps neither its version nor the options
    if (!read(in.readUInt8(&version), outProblem))
    {
        return NULL;
    }
    if (version <= LAST_OLD_SKILL)
    {
        int episode = 0;
        int map = 0;
        if (!read(in.readUInt8(&episode), outProblem) || !read(in.readUInt8(&map), outProblem) ||
            !importPlayers(in, playing, outProblem))
        {
            return NULL;
        }
        const long remaining = length - OLD_HEADER_SIZE - DoomDemo::MAXIMUM_PLAYERS;
        if (!importCommands(in, remaining, countOf(playing), FALSE, &commands, outProblem) ||
            !endedAtTheMarker(remaining, commands.size(), countOf(playing), FALSE, &ended, outProblem))
        {
            return NULL;
        }
        if (!ended)
        {
            int endMarker = 0;
            if (!read(in.readUInt8(&endMarker), outProblem) || !checkEndMarker(endMarker, outProblem))
            {
                return NULL;
            }
        }
        if (!skipTheRest(in, restAfterTheEnd(remaining, commands.size(), FALSE), outProblem))
        {
            return NULL;
        }
        return new DoomDemo(DoomDemo::NO_VERSION, version, episode, map, 0, FALSE, FALSE, FALSE, 0, playing,
                            commands);
    }
    if (version < FIRST_VERSION || version > DoomDemo::LONG_TICS_VERSION)
    {
        // A demo of another engine (Heretic, Hexen, Boom, ...)
        if (in.skip(length - 1) != PERSISTENCE_OK)
        {
            *outProblem = "DoomDemoPersistence: can not skip the lump";
        }
        return NULL;
    }
    int skill = 0;
    int episode = 0;
    int map = 0;
    int deathmatch = 0;
    int respawn = 0;
    int fast = 0;
    int noMonsters = 0;
    int consolePlayer = 0;
    if (!read(in.readUInt8(&skill), outProblem) || !read(in.readUInt8(&episode), outProblem) ||
        !read(in.readUInt8(&map), outProblem) || !read(in.readUInt8(&deathmatch), outProblem) ||
        !read(in.readUInt8(&respawn), outProblem) || !read(in.readUInt8(&fast), outProblem) ||
        !read(in.readUInt8(&noMonsters), outProblem) || !read(in.readUInt8(&consolePlayer), outProblem) ||
        !importPlayers(in, playing, outProblem))
    {
        return NULL;
    }
    const BOOLEAN longTics = version == DoomDemo::LONG_TICS_VERSION;
    const long remaining = length - HEADER_SIZE - DoomDemo::MAXIMUM_PLAYERS;
    if (!importCommands(in, remaining, countOf(playing), longTics, &commands, outProblem) ||
        !endedAtTheMarker(remaining, commands.size(), countOf(playing), longTics, &ended, outProblem))
    {
        return NULL;
    }
    if (!ended)
    {
        int endMarker = 0;
        if (!read(in.readUInt8(&endMarker), outProblem) || !checkEndMarker(endMarker, outProblem))
        {
            return NULL;
        }
    }
    if (!skipTheRest(in, restAfterTheEnd(remaining, commands.size(), longTics), outProblem))
    {
        return NULL;
    }
    return new DoomDemo(version, skill, episode, map, deathmatch, respawn != 0, fast != 0, noMonsters != 0,
                        consolePlayer, playing, commands);
}

BOOLEAN DoomDemoPersistence::importPlayers(PersistenceElement &in, BOOLEAN *outPlaying, String *outProblem)
{
    PersistenceLabel *label = in.startLabel(PLAYERS_TYPE, "playersInGame");
    BOOLEAN imported = TRUE;
    long i;

    for (i = 0; i < DoomDemo::MAXIMUM_PLAYERS && imported; i++)
    {
        int inGame = 0;
        imported = read(in.readUInt8(&inGame), outProblem);
        outPlaying[i] = inGame != 0;
    }
    in.endLabel(label);
    if (!imported)
    {
        return FALSE;
    }
    if (countOf(outPlaying) == 0)
    {
        *outProblem = "DoomDemoPersistence: nobody plays";
        return FALSE;
    }
    return TRUE;
}

long DoomDemoPersistence::countOf(const BOOLEAN *playing)
{
    long count = 0;
    long i;

    for (i = 0; i < DoomDemo::MAXIMUM_PLAYERS; i++)
    {
        count += playing[i] ? 1 : 0;
    }
    return count;
}

long DoomDemoPersistence::commandSize(BOOLEAN longTics)
{
    return longTics ? 5 : 4;
}

/**
The tics that fit in the remaining bytes before the END_MARKER
*/
long DoomDemoPersistence::ticsOf(long remaining, long players, BOOLEAN longTics)
{
    const long tics = (remaining - 1) / (commandSize(longTics) * players);

    return tics > 0 ? tics : 0;
}

/**
Whether the commands read ended at a command that starts with the
END_MARKER; else the END_MARKER follows them. Throws IOException when
there is no room for it
*/
BOOLEAN DoomDemoPersistence::endedAtTheMarker(long remaining, long commandCount, long players, BOOLEAN longTics,
                                              BOOLEAN *outEnded, String *outProblem)
{
    if (commandCount < ticsOf(remaining, players, longTics) * players)
    {
        *outEnded = TRUE;
        return TRUE;
    }
    if (commandCount * commandSize(longTics) >= remaining)
    {
        *outProblem = "DoomDemoPersistence: the lump ends before the end marker";
        return FALSE;
    }
    *outEnded = FALSE;
    return TRUE;
}

BOOLEAN DoomDemoPersistence::skipTheRest(PersistenceElement &in, long count, String *outProblem)
{
    if (count > 0 && in.skip(count) != PERSISTENCE_OK)
    {
        *outProblem = "DoomDemoPersistence: can not skip the lump";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomDemoPersistence::checkEndMarker(int endMarker, String *outProblem)
{
    if (endMarker != END_MARKER)
    {
        *outProblem = "DoomDemoPersistence: no end marker after the commands";
        return FALSE;
    }
    return TRUE;
}

/**
The bytes after the END_MARKER
*/
long DoomDemoPersistence::restAfterTheEnd(long remaining, long commandCount, BOOLEAN longTics)
{
    const long rest = remaining - commandCount * commandSize(longTics) - 1;

    return rest > 0 ? rest : 0;
}

/**
The commands of the remaining bytes, up to a command that starts with the
END_MARKER
*/
BOOLEAN DoomDemoPersistence::importCommands(PersistenceElement &in, long remaining, long players, BOOLEAN longTics,
                                            ArrayList<DoomTicCommand> *outCommands, String *outProblem)
{
    const long tics = ticsOf(remaining, players, longTics);
    BOOLEAN ended = FALSE;
    BOOLEAN imported = TRUE;
    PersistenceLabel *label = in.startLabel(COMMANDS_TYPE, "commands");
    long i;

    outCommands->ensureCapacity(tics * players);
    for (i = 0; i < tics * players && !ended && imported; i++)
    {
        PersistenceLabel *commandLabel = in.startLabel(COMMAND_TYPE, "command");
        int forwardMove = 0;
        imported = read(in.readInt8(&forwardMove), outProblem);
        ended = imported && (forwardMove & 0xFF) == END_MARKER;
        if (imported && !ended)
        {
            int sideMove = 0;
            int turn = 0;
            int buttons = 0;
            long angleTurn = 0;
            imported = read(in.readInt8(&sideMove), outProblem);
            if (imported && longTics)
            {
                imported = read(in.readInt16LE(&turn), outProblem);
                angleTurn = turn;
            }
            else if (imported)
            {
                imported = read(in.readUInt8(&turn), outProblem);
                angleTurn = (long)(short)(((long)turn) << 8);
            }
            imported = imported && read(in.readUInt8(&buttons), outProblem);
            if (imported)
            {
                outCommands->add(DoomTicCommand(forwardMove, sideMove, angleTurn, buttons));
            }
        }
        in.endLabel(commandLabel);
    }
    in.endLabel(label);
    if (!imported)
    {
        return FALSE;
    }
    if (outCommands->size() % players != 0)
    {
        *outProblem = "DoomDemoPersistence: the last tic has not the commands of every player";
        return FALSE;
    }
    return TRUE;
}
